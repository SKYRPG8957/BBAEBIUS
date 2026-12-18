"""Check CP03 Development wiring and optionally inspect local UE runs."""
from argparse import ArgumentParser
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
CODE = ROOT / "Source" / "BBAEBIUS"


def read(file):
    return file.read_text(encoding="utf-8-sig", errors="replace")


def wiring():
    mode = read(CODE / "ArenaMode.cpp")
    smoke = read(ROOT / "Scripts" / "VerifyArena.ps1")
    replay = read(CODE / "ReplayCheck.inl")
    visit = read(CODE / "ArmoryCheck.inl")
    tick = mode.split("void AArenaHUD::Tick(", 1)[1].split("void AArenaHUD::DrawHUD(", 1)[0]
    assert tick.index("Replay.BeforeTick(") < tick.index("TickPrologue(")
    room, normal = tick.split("if(Runtime->InArmory()){", 1)[1].split("if(Runtime->Store.Room)", 1)
    capture = "if(Runtime->Reel)Runtime->Capture();"
    assert room.count(capture) == normal.count(capture) == 1
    assert room.index("Store.Frame(") < room.index(capture) < room.index("return;")
    placement = mode.split("void PlaceArenaCamera(",1)[1].split("int ReadButtons(",1)[0]
    assert placement.index("SetGameCameraCutThisFrame()") < placement.index("Camera->SetActorLocationAndRotation(Eye,Facing);")
    # The intro has its own ShotEye. Verify the ordinary combat camera.
    assert normal.index("PlaceArenaCamera(PlayerOwner,ViewCamera,Eye,Angle,ShotChange);") < normal.index(capture)
    assert '#include "ReplayCheck.inl"' in mode
    assert "FReplayCheck::VerifyKeys(G)" in mode
    assert "FReplayCheck::ReelKeys(Duel)" in mode
    assert "Replay.Request(File,CheckFrame-46" in mode
    assert "void CaptureSound()" in mode and "Replay.Shots*1600" in mode
    audio=mode.split("void CaptureSound()",1)[1].split("bool Injury=",1)[0]
    assert "MixVoices(Stereo,N)" in audio and "Mixer.render(Stereo,N" in audio
    assert "Recorded.render" not in mode
    tech=read(CODE / "TechnicalTest.inl")
    assert 'Recorded.' in tech and 'Sand::ArenaAudio Recorded;' in mode
    assert mode.index('Sand::ArenaAudio Recorded;') < mode.index('#include "TechnicalTest.inl"')
    assert "if(Reel){CaptureSound();return;}" in mode
    assert "if(Visit.age<.45f)return 0" in mode
    assert "Game.longStory()&&!Game.card.teams()&&Sand::storyBoss(Game.level)?32:0" in mode
    assert "ARENA_REPLAY_FAIL" in replay and "RequestExitWithStatus(false,7)" in replay
    assert "CheckFrame>14000" not in mode and "CheckFrame>985" not in mode
    for flag in ("ARENA_VERIFY_END", "ARENA_CAPTURE_END"):
        assert flag in smoke and flag in replay
    assert "-ar 24000 -ac 1" in smoke and "0..8" in smoke
    assert "ARENA_RING_END failures=0 shots=16" in smoke
    assert "ARENA_SHOP_END failures=0 shots=13 files=13" in smoke
    for item in re.findall(r"foreach\(\$Step in (.+?)\)", smoke):
        for name in re.findall(r"'([a-z_]+)'", item):
            assert f'TEXT("{name}")' in visit, name
    print("Development hooks and VerifyArena markers OK")


def baseline(logs):
    verify = read(logs / "ArenaVerify.log")
    movie = read(logs / "Reel.log")
    ring = read(logs / "ArenaRingTest.log")
    shop = read(logs / "ArenaShopTest.log")
    assert ring.count("failed=player_camera") == 16
    assert "ARENA_RING_END failures=16 shots=16 frames=384 files=16" in ring
    assert "SHOP_CHECK timeout pass=0 level=1 frame=1623 gold=15" in shop
    assert "ARENA_SHOP_END failures=2 shots=10 files=10 movie=0 frames=1751" in shop
    assert "Arena verify 6 : phase 1, round 5, wins 5" in verify
    assert "ARENA_VERIFY_END" not in verify and "Arena verify 7 " not in verify
    assert "IMPACT bodies=15 sim=1" in movie and "ARENA_CAPTURE_END" not in movie
    print("CP03 baseline confirmed: 16 camera rejects, shop timeout, verify 5 wins, reel unfinished")


def png(file):
    assert file.stat().st_size > 8192, file
    with file.open("rb") as stream:
        assert stream.read(8) == b"\x89PNG\r\n\x1a\n", file
        stream.seek(-8, 2)
        assert stream.read(4) == b"IEND", file


def results(logs, saved):
    verify = read(logs / "ArenaVerify.log")
    movie = read(logs / "ArenaReel.log")
    assert "ARENA_REPLAY_FAIL" not in verify + movie
    assert "ARENA_VERIFY_END shots=9" in verify
    assert verify.count("IMPACT bodies=15 sim=1") >= 6
    fall = re.search(r"CHAOS DROP hip=([\d.]+)", verify)
    assert fall and float(fall[1]) <= 60
    for index in range(9):
        capture = saved / f"Arena{index:02d}.png"
        png(capture)
        if index in (3,6):
            # Black cuts compress to a single colour (under 16 KiB at 1080p).
            assert capture.stat().st_size > 100_000, "verify captured the fade"
    end = re.search(r"ARENA_CAPTURE_END frames=(\d+) phase=1 parries=([1-9]\d*)", movie)
    assert end and int(end[1]) > 0
    count = int(end[1])
    for index in range(count):
        png(saved / "Reel" / f"{index:05d}.png")
    track = (saved / "Reel" / "Soundtrack.pcm").read_bytes()
    assert len(track) == count * 1600 and any(track)
    print(f"Verified 9 stills and {count} movie frames with {len(track)} PCM bytes")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--baseline", type=Path, help="Original CP03Review logs")
    parser.add_argument("--logs", type=Path, help="Fresh VerifyArena.ps1 -Record log directory")
    parser.add_argument("--saved", type=Path, help="Matching game Saved directory")
    args = parser.parse_args()
    if bool(args.logs) != bool(args.saved):
        parser.error("--saved and --logs must be supplied together")
    if not __debug__:
        parser.error("Run without -O so assertions are enabled")
    wiring()
    if args.baseline:
        baseline(args.baseline)
    if args.logs:
        results(args.logs, args.saved)
