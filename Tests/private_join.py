"""Exercise a running private-match QA host with 19 real loopback TCP clients.

Use --port 27816 --code <six digits>. No discovery or external endpoints.
The host sets storm, bans maces, starts when ready and returns after results.
"""
import argparse
import math
import select
import socket
import struct
import sys
import time

HELLO, ACTION, INPUT, PULSE, ROOM, FRAME, NOTICE, REJECT = range(1, 9)
LOBBY, COUNTDOWN, PLAYING, RESULTS, LOADING = range(5)
PREPARED, CHARACTER, VARIANT = 9, 11, 12
WEAPON, READY, WEATHER = 1, 2, 3
DENIED, INVALID, BANNED = 3, 4, 6
WRONG_CODE, FULL = 4, 5
VERSION = 4
HEADER = struct.Struct("<2sBBH")
GREETING = struct.Struct("<I16s")
SEATS = struct.Struct("<6BIHI20s")
PROFILE = struct.Struct("<B16s")
ROOM_BYTES = SEATS.size + 20 * PROFILE.size
FRAME_HEADER, FIGHTER_SIZE = 42, 240
# Health, impact and base armour, in the same order as PrivateIdentity.h.
CHAMPIONS = ((100, 100, 0), (91, 110, 0), (95, 105, 0),
             (108, 93, 0), (94, 96, 12), (102, 98, 0), (100, 104, 0))
INPUT_PERIOD = 1 / 25
TIMEOUT = 60
now = time.monotonic


def require(ok, message):
    if not ok:
        raise ValueError(message)


def packet(op, data=b""):
    return HEADER.pack(b"BR", VERSION, op, len(data)) + data


def profile(data, slot, present):
    packed, encoded = PROFILE.unpack_from(data, SEATS.size + PROFILE.size * slot)
    name = encoded.decode("utf-16-le").rstrip("\x00")
    hero, variant = packed & 7, packed >> 3
    require(hero < len(CHAMPIONS) and variant < 2, "invalid character or skin")
    require(all((c.isascii() and (c.isalnum() or c == "_")) or "가" <= c <= "힣" for c in name),
            "invalid name or nonzero padding")
    require(present or (not packed and not name), "vacant seat retained a profile")
    return hero, variant, name


class Peer:
    def __init__(self, port, name):
        self.name = name
        self.profiles = ()
        self.expected = None
        self.sock = socket.create_connection(("127.0.0.1", port), timeout=3)
        self.sock.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        self.buffer = bytearray()
        self.slot = self.stage = self.reject = None
        self.seats = b""
        self.round = self.revision = self.duration = 0
        self.frames = self.pulses = self.inputs = 0
        self.first_frame = self.last_frame = None
        self.spawn_x = None
        self.moved = self.swung = False
        self.loaded_revision = None
        self.next_pulse = now() + 1
        self.next_input = 0
        self.denied = self.expect_denial = 0
        self.configured = self.counting = self.won = False
        self.finish = False
        self.field = {}
        self.result = None

    def action(self, kind, value):
        self.sock.sendall(packet(ACTION, struct.pack("<BBI", kind, value, self.revision)))

    def send_due(self, t, drive):
        if t >= self.next_pulse:
            self.sock.sendall(packet(PULSE))
            self.next_pulse = t + 1
        if drive and self.stage == PLAYING and t >= self.next_input:
            # W and brief left-button presses, facing the opposing spawn.
            yaw = 62832 if self.seats[self.slot] & 2 else 31416
            keys = 1 | (16 if self.inputs % 40 < 5 else 0)
            if self.finish and self.field:
                # Keep all twenty sockets open. Both teams swing, then the red
                # side stops attacking while blue closes on remaining targets.
                x, y, hp = self.field[self.slot]
                red = self.seats[self.slot] & 2
                enemies = [(xx - x, yy - y) for i, (xx, yy, life) in self.field.items()
                           if life and (self.seats[i] & 2) != red]
                keys = 0
                if hp and enemies:
                    dx, dy = min(enemies, key=lambda v: math.hypot(*v))
                    gap = math.hypot(dx, dy) / 128
                    yaw = round((math.atan2(dy, dx) + math.pi) * 10000)
                    if gap > 1.18:
                        keys |= 1
                    if gap < 2.15 and (not red or self.duration < 5200) and self.inputs % 33 < 13:
                        keys |= 16
            sample = struct.pack("<IIHHBBI", self.round, keys, yaw, 15000, 0, 0, 0)
            self.sock.sendall(packet(INPUT, sample))
            self.inputs += 1
            # Keep a fixed cadence despite timer granularity. Skip missed
            # samples on a stall instead of flooding the host to catch up.
            self.next_input += INPUT_PERIOD
            if self.next_input <= t:
                self.next_input = t + INPUT_PERIOD

    def read(self):
        chunk = self.sock.recv(65536)
        require(chunk, f"seat {self.slot} disconnected")
        self.buffer.extend(chunk)
        while len(self.buffer) >= HEADER.size:
            magic, version, op, n = HEADER.unpack_from(self.buffer)
            require(magic == b"BR" and version == VERSION and n <= 16384, "invalid header")
            end = HEADER.size + n
            if len(self.buffer) < end:
                break
            body = bytes(self.buffer[HEADER.size:end])
            del self.buffer[:end]
            self.accept(op, body)

    def accept(self, op, data):
        if op == PULSE:
            require(not data, "unexpected pulse body")
            self.pulses += 1
        elif op == REJECT:
            require(len(data) == 1 and self.slot is None, "unexpected rejection")
            self.reject = data[0]
        elif op == NOTICE:
            require(self.expect_denial and data == bytes([self.expect_denial]), "unexpected action response")
            self.denied, self.expect_denial = self.expect_denial, 0
        elif op == ROOM:
            require(len(data) == ROOM_BYTES == 376, "invalid room size")
            slot, stage, sky, limit, winner, bans, number, ms, revision, seats = SEATS.unpack_from(data)
            require(1 <= slot < 20 and self.slot in (None, slot), "seat changed")
            require(stage <= LOADING and 1 <= limit <= 10 and bans < 7 and sky <= 2, "room rules")
            require(ms <= 3000 and (not ms or stage == COUNTDOWN), "countdown mismatch")
            require((winner != 0) == (stage == RESULTS), "stage/result mismatch")
            require(seats[0] & 1 and seats[slot] & 1, "missing host or guest")
            self.profiles = tuple(profile(data, i, bool(s)) for i, s in enumerate(seats))
            require(self.profiles[slot][2] == self.name, "my name changed in transit")
            for i, s in enumerate(seats):
                if self.expected is not None and s:
                    require(self.profiles[i] == self.expected[i], "roster profile changed")
                weapon = (s >> 2) & 3
                require(not s or (s & 1 and s <= 31 and weapon < 3 and not bans & (1 << weapon)),
                        "invalid or banned equipment")
            settings = (sky, limit, bans) == (1, 10, 2)
            require(not self.configured or settings, "host rules were changed")
            self.configured = settings
            self.slot, self.stage, self.round = slot, stage, number
            self.seats, self.revision = seats, revision
            if stage == LOADING and self.loaded_revision != revision:
                self.loaded_revision = revision
                self.action(PREPARED, 0)
            if stage == COUNTDOWN:
                require(self.loaded_revision == revision, "skipped loading barrier")
                require(all(s & 16 for s in seats[1:]), "start before all guests were ready")
                self.counting = True
            if stage == RESULTS:
                require(winner == 1, "expected team zero to win")
                self.won = True
        elif op == FRAME:
            require(self.stage in (PLAYING, RESULTS), "out-of-stage frame")
            require(data[:4] == b"BPS3" and len(data) > FRAME_HEADER, "invalid battle frame")
            mask, ms = struct.unpack_from("<II", data, 4)
            active = [i for i, flags in enumerate(self.seats) if flags]
            require(mask == sum(1 << i for i in active), "frame and room seat masks differ")
            require(len(data) == FRAME_HEADER + FIGHTER_SIZE * len(active), "incomplete seat data")
            require(data[12] == 1 and data[13] == 2, "storm not active in simulation")
            # Snapshot::Wire::seat includes slot, fixed-point position and
            # swingSerial. Confirm our own inputs reached the simulation.
            base = FRAME_HEADER + FIGHTER_SIZE * active.index(self.slot)
            require(data[base + 2] == self.slot, "wrong fighter in snapshot")
            chosen = (self.seats[self.slot] >> 2) & 3
            require(data[base + 4] == (3 if chosen == 2 else 0) and data[base + 5] == 0,
                    "chosen sword or spear did not reach the fighter")
            if self.finish:
                require(len(active) == 20, "a participant left before the field verdict")
            for row, i in enumerate(active):
                pos = FRAME_HEADER + FIGHTER_SIZE * row
                require(data[pos + 2] == i, "wrong snapshot seat order")
                hp, maximum = struct.unpack_from("<HH", data, pos + 42)
                health, impact, plate = CHAMPIONS[self.profiles[i][0]]
                require(maximum == health * 64 and hp <= maximum, "incorrect combatant health")
                armour, power = struct.unpack_from("<BH", data, pos + 53)
                require(armour == (plate * 255 + 50) // 100 and power == (impact * 256 + 50) // 100,
                        "character statistics did not reach the fighter")
                if self.finish:
                    xx, yy = struct.unpack_from("<HH", data, pos + 18)
                    self.field[i] = xx, yy, hp
            if self.finish and self.stage == RESULTS:
                self.result = (ms, tuple(self.field[i][2] for i in active))
            x = struct.unpack_from("<H", data, base + 18)[0]
            swings = struct.unpack_from("<I", data, base + 62)[0]
            if self.spawn_x is None:
                self.spawn_x = x
            sign = -1 if self.seats[self.slot] & 2 else 1
            self.moved |= (x - self.spawn_x) * sign >= 128  # at least one metre
            self.swung |= swings > 0
            require(ms >= self.duration, "battle clock went backwards")
            self.duration = ms
            if self.first_frame is None:
                self.first_frame = now()
            self.last_frame = now()
            self.frames += 1
        else:
            raise ValueError("unexpected server operation")


class Clients:
    def __init__(self, port):
        self.port = port
        self.peers = []
        self.drive = False

    def wait(self, label, done, deadline=None):
        end = now() + TIMEOUT if deadline is None else deadline
        while not done():
            t = now()
            if t >= end:
                raise TimeoutError(label)
            for p in self.peers:
                require(p.reject is None, f"{label} rejected")
                p.send_due(t, self.drive)
            live = {p.sock: p for p in self.peers}
            wake = min((p.next_input for p in self.peers if self.drive and p.stage == PLAYING),
                       default=t + .05)
            readable, _, _ = select.select(list(live), [], [], max(0, min(.05, wake-t, end-t)))
            for sock in readable:
                live[sock].read()

    def delay(self, seconds, label):
        until = now() + seconds
        self.wait(label, lambda: now() >= until)

    def connect(self, code, fragmented=False, reject=None, deadline=None):
        peer = Peer(self.port, f"검투사{len(self.peers) + 1:02d}")
        self.peers.append(peer)
        hello = packet(HELLO, GREETING.pack(code, peer.name.encode("utf-16-le")))
        if fragmented:
            peer.sock.sendall(hello[:2])
            self.delay(.08, "partial header")
            peer.sock.sendall(hello[2:11])  # split the first Korean UTF-16 code unit
            self.delay(.08, "partial body")
            require(peer.slot is None and peer.reject is None, "accepted incomplete hello")
            hello = hello[11:]
        peer.sock.sendall(hello)
        self.wait("handshake", lambda: peer.slot is not None or peer.reject is not None, deadline)
        require(peer.reject == reject, "unexpected handshake outcome")
        if reject is not None:
            self.drop(peer)

    def drop(self, peer):
        self.peers.remove(peer)
        try:
            peer.sock.shutdown(socket.SHUT_RDWR)
        except OSError:
            pass
        peer.sock.close()

    def run(self, code, finish=False):
        self.connect(code + 1 if code < 999999 else code - 1, reject=WRONG_CODE)
        print("PASS incorrect code rejected", flush=True)
        guests = self.peers
        end = now() + TIMEOUT
        for i in range(19):
            self.connect(code, fragmented=i == 0, deadline=end)
        for peer in guests:
            peer.finish = finish
        require(sorted(p.slot for p in guests) == list(range(1, 20)), "duplicate seats")
        self.wait("10v10 roster", lambda: all(p.stage == LOBBY and p.configured and all(p.seats)
                  and p.seats == guests[0].seats and p.profiles == guests[0].profiles for p in guests))
        require(sum(bool(s & 2) for s in guests[0].seats) == 10, "expected 10v10")
        actor = guests[0]
        for kind, value, refusal in ((WEATHER, 2, DENIED), (WEAPON, 1, BANNED),
                                     (CHARACTER, len(CHAMPIONS), INVALID), (VARIANT, 2, INVALID)):
            actor.denied, actor.expect_denial = 0, refusal
            actor.action(kind, value)
            self.wait(f"action {kind} denial", lambda: actor.denied == refusal)
        # Opposing pairs share a class but wear different skins.
        expected = list(actor.profiles)
        for peer in guests:
            i = peer.slot
            hero, variant = (i // 2) % len(CHAMPIONS), i % 2
            expected[i] = (hero, variant, peer.name)
            peer.action(CHARACTER, hero)
            peer.action(VARIANT, variant)
            if i % 4 >= 2:
                peer.action(WEAPON, 2)
        require(len({name for _, _, name in expected[1:]}) == 19, "duplicate guest names")
        require(len({(hero, skin) for hero, skin, _ in expected[1:]}) == 2 * len(CHAMPIONS), "missing hero or skin")
        expected = tuple(expected)
        self.wait("mixed profiles and equipment", lambda: all(
            p.profiles == expected and
            all((s >> 2) & 3 == (2 if i % 4 >= 2 else 0) for i, s in enumerate(p.seats))
            for p in guests))
        for peer in guests:
            peer.expected = expected
        self.connect(code, reject=FULL)
        print("PASS split hello, 19 distinct Korean names, 10v10, seven heroes, both skins, mixed weapons,"
              " invalid profiles, banned mace, guest weather change and overflow rejected", flush=True)
        self.delay(2, "lobby settle")
        # Observe each ready flag in all clients before sending the next.
        end = now() + TIMEOUT
        for peer in guests:
            peer.action(READY, 1)
            self.wait("ready", lambda: all(p.seats[peer.slot] & 16 for p in guests), end)
        self.wait("match start", lambda: all(p.counting and p.stage == PLAYING for p in guests))
        self.drive = True
        print("PASS 19 ready, all loaded, countdown and start", flush=True)

        if finish:
            self.wait("uninterrupted match", lambda: all(p.won and p.result for p in guests))
            self.drive = False
            require(len({p.result for p in guests}) == 1, "inconsistent final tick or health")
            elapsed, hp = guests[0].result
            require(all(p.moved and p.swung for p in guests), "missing movement or attack")
            require(not any(hp[1::2]) and any(hp[::2]), "red team still active or unexpected draw")
            self.wait("full rematch lobby", lambda: all(p.stage == LOBBY and all(p.seats)
                      and not any(s & 16 for s in p.seats) for p in guests))
            print(f"PASS 20 seats through elimination at {elapsed}ms, identical verdict and health,"
                  " all connected for rematch", flush=True)
            return

        def played():
            require(all(p.stage == PLAYING for p in guests), "match ended before disconnect test")
            return all(p.frames >= 20 and p.last_frame-p.first_frame >= 10 and p.pulses and p.duration > 0
                       for p in guests)

        self.wait("ten seconds of frames", played)
        self.drive = False
        require(all(p.moved and p.swung for p in guests), "missing movement or attack in snapshots")
        print(f"PASS all guests 10s, movement, attacks, frames={min(p.frames for p in guests)}.."
              f"{max(p.frames for p in guests)}, inputs={min(p.inputs for p in guests)}.."
              f"{max(p.inputs for p in guests)}", flush=True)
        for peer in list(guests):
            if peer.seats[peer.slot] & 2:
                self.drop(peer)
        require(len(guests) == 9, "unexpected team sizes")
        self.wait("team zero victory", lambda: all(p.won for p in guests))
        self.wait("return to lobby", lambda: all(p.stage == LOBBY and sum(bool(s) for s in p.seats) == 10
                  and not any(s & 18 for s in p.seats) for p in guests))
        print("PASS team one left, team zero won, host and nine guests back in lobby", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=27816)
    parser.add_argument("--code", required=True)
    parser.add_argument("--finish-on-field", action="store_true",
                        help="play to elimination without disconnecting any participant")
    args = parser.parse_args()
    if not 1 <= args.port <= 65535:
        parser.error("invalid port")
    if not (len(args.code) == 6 and args.code.isascii() and args.code.isdecimal() and args.code[0] != "0"):
        parser.error("expected a six-digit room code")
    clients = Clients(args.port)
    try:
        clients.run(int(args.code), args.finish_on_field)
    except (OSError, ValueError) as error:
        print("FAIL", error, file=sys.stderr)
        return 1
    finally:
        for peer in list(clients.peers):
            clients.drop(peer)
    return 0


if __name__ == "__main__":
    sys.exit(main())
