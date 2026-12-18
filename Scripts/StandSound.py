"""Offline preparation of recorded reactions for StandSound.h. Python 3.9+."""
import argparse
import array
import hashlib
import math
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
import wave

# Team-verified CC0 previews. URLs are attribution only. Never fetch audio here.
SOURCES = {
    829453: ("itmightgetloud", "71acd26f6bccdacb1c30d4cb299ff400917dec2856adc3c9414a8609d04acfdc"),
    486203: ("craigsmith", "ada1f0e4674c3ce824287e535a9e30a01d7f5c6af1e437d35f42298b93059ecf"),
    504621: ("NeoSpica", "f50512b9c3ab549220bf3fcf68033a617befbd2e86296ab08c473bc91606a2e7"),
    57587: ("cognito%20perceptu", "a0ea664b28c787822381c10eddbc77a220ab66e89b312536775c92d9313fbd26"),
    410868: ("NobodyYouKnowOf", "1a9bff552c657a8cb0f0c67abb7e81a4bd2b39619be4cce0fa35de2848f1a081"),
}

RATE = 24000
LIMIT = 8 * 1024 * 1024
HEADER = struct.Struct("<4sHHII")
ENTRY = struct.Struct("<HHI")
# Seconds in the exact source preview. Reject intelligible words, pronounced
# whistles and long tails. Rise and jubilation retain the stadium's build-up.
GROUPS = (
    ("rise", ((829453, .35, 2.37, 5050), (829453, 14.56, 17.10, 4780),
              (829453, 22.08, 23.70, 4650))),
    ("jubilation", ((829453, 33.91, 36.81, 4900), (829453, 52.55, 55.84, 4850))),
    ("protest", ((486203, 8.92, 10.87, 3100), (486203, 18.52, 20.67, 2950),
                 (486203, 26.55, 28.67, 3120))),
    ("boo", ((504621, 1.425, 2.92, 695), (504621, 4.22, 5.72, 670))),
    ("whoop", ((410868, .13, 1.01, 2580), (57587, 1.69, 3.16, 3530))),
    ("clap", ((57587, .18, 1.17, 7180), (57587, 3.26, 4.99, 7200))),
    ("murmur", ((829453, 47.51, 49.14, 3100), (829453, 50.88, 52.43, 3140))),
)


def local(value):
    name = os.fspath(value)
    if not name or name.startswith(("//", "\\\\")) or "://" in name:
        raise ValueError("Local file paths only")
    return Path(value)


def read_sources(folder):
    root = local(folder).resolve(strict=True)
    audio = {}
    for key, (artist, expected) in SOURCES.items():
        path = root / f"{key}.mp3"
        if path.is_symlink() or not path.is_file() or path.stat().st_size > 8_000_000:
            raise ValueError(f"Missing or unsafe input {path}")
        raw = path.read_bytes()
        if hashlib.sha256(raw).hexdigest() != expected:
            raise ValueError(f"SHA-256 mismatch for {key}.mp3")
        print(f"CC0 https://freesound.org/people/{artist}/sounds/{key}/ {expected}")
        audio[key] = raw
    return audio


def decode(ffmpeg, data, begin, end, high):
    # Pipe only verified bytes to a forced MP3 demuxer. No network protocols,
    # external manifests, user filter strings or writes to the source folder.
    filters = (f"atrim=start={begin}:end={end},asetpts=PTS-STARTPTS,"
               f"highpass=f=90:p=2,lowpass=f={high}:p=2")
    if high < 1000:
        filters += f",lowpass=f={high + 150}:p=2"
    cmd = [str(ffmpeg), "-hide_banner", "-nostdin", "-v", "error",
           "-protocol_whitelist", "pipe", "-f", "mp3", "-i", "pipe:0",
           "-vn", "-sn", "-dn", "-af", filters, "-ac", "1", "-ar", str(RATE),
           "-f", "f32le", "pipe:1"]
    result = subprocess.run(cmd, input=data, stdout=subprocess.PIPE,
                            stderr=subprocess.PIPE, check=False, timeout=45)
    if result.returncode:
        raise ValueError(result.stderr.decode("utf-8", errors="replace")[:500])
    samples = array.array("f")
    samples.frombytes(result.stdout)
    if sys.byteorder != "little":
        samples.byteswap()
    if abs(len(samples) - (end - begin) * RATE) > 32:
        raise ValueError("Incomplete segment")
    return samples


def master(samples, category):
    count = len(samples)
    if count < RATE // 4 or count > RATE * 6:
        raise ValueError("Invalid clip duration")
    if not all(math.isfinite(s) for s in samples):
        raise ValueError("Non-finite sample")
    centre = math.fsum(samples) / count
    energy = math.sqrt(math.fsum((v - centre) ** 2 for v in samples) / count)
    if energy < 1.e-5:
        raise ValueError("Silent segment")
    # Preserve attack and decay within a take. A static soft knee protects
    # isolated applause peaks, with zero crossing at both edit boundaries.
    scale = (.192 if category == "clap" else .213) / energy
    attack = int((.016 if category in ("clap", "whoop") else .047) * RATE)
    release = min(count // 3, int((.145 if category in ("clap", "whoop") else .29) * RATE))
    output = array.array("h")
    for i, sample in enumerate(samples):
        v = (sample - centre) * scale
        if abs(v) > .59:
            v = math.copysign(.59 + .31 * math.tanh((abs(v) - .59) / .31), v)
        t = min(1., i / attack, (count - 1 - i) / release)
        output.append(round(32767 * v * t * t * (3 - 2 * t)))
    if sys.byteorder != "little":
        output.byteswap()
    return output.tobytes()


def checksum(raw):
    h = 2166136261
    for b in raw:
        h = ((h ^ b) * 16777619) & 0xffffffff
    return h


def build(ffmpeg, audio):
    payload = bytearray()
    preview = bytearray()
    count = 0
    for kind, (category, cuts) in enumerate(GROUPS):
        if not 2 <= len(cuts) <= 4:
            raise ValueError("Expected 2 to 4 takes per group")
        for variant, (key, begin, end, high) in enumerate(cuts):
            data = master(decode(ffmpeg, audio[key], begin, end, high), category)
            payload.extend(ENTRY.pack(kind, variant, len(data) // 2))
            payload.extend(data)
            preview.extend(data)
            preview.extend(bytes(2 * RATE // 5))
            count += 1
            print(f"{category} {variant} {key} {begin:.3f}-{end:.3f} {len(data) // 2} frames")
    if len(payload) + HEADER.size > LIMIT:
        raise ValueError("Stand bank exceeds size limit")
    bank = HEADER.pack(b"BSC1", RATE, count, len(payload), checksum(payload)) + payload
    return bank, preview


def write(path, payload, preview=False):
    path.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=path.parent, delete=False) as handle:
        tmp = Path(handle.name)
    try:
        if preview:
            with wave.open(str(tmp), "wb") as output:
                output.setparams((1, 2, RATE, 0, "NONE", "not compressed"))
                output.writeframes(payload)
        else:
            tmp.write_bytes(payload)
        os.replace(tmp, path)
    finally:
        tmp.unlink(missing_ok=True)


def destination(value, suffix, source):
    path = local(value)
    if path.is_symlink() or path.suffix.lower() != suffix or source.resolve() in path.resolve().parents:
        raise ValueError(f"Expected a separate output folder and {suffix} extension")
    return path


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", default="Saved/StandAudio")
    parser.add_argument("--output", default="Saved/Stand.bsc")
    parser.add_argument("--audition", help="Optional sequential WAV of all prepared takes")
    parser.add_argument("--ffmpeg", default="ffmpeg")
    opt = parser.parse_args(argv)
    source = local(opt.source)
    bank_path = destination(opt.output, ".bsc", source)
    demo = destination(opt.audition, ".wav", source) if opt.audition else None
    tool = shutil.which(str(local(opt.ffmpeg)))
    if not tool:
        raise ValueError("Specify a local ffmpeg executable with --ffmpeg")
    data, preview = build(tool, read_sources(source))
    if demo:
        write(demo, preview, True)
    write(bank_path, data)
    print(f"Stand bank {bank_path} {len(data)} bytes SHA-256 {hashlib.sha256(data).hexdigest()}")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, subprocess.TimeoutExpired) as exc:
        sys.exit(f"StandSound failed. {exc}")
