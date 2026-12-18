"""python -B Tests/stand_sound.py [Saved/Stand.bsc]. No network or private inputs required."""
import array
import contextlib
import hashlib
import io
import math
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from unittest import mock
import wave

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Scripts"))
import StandSound as prep  # noqa: E402

LOCAL_BANK = Path(sys.argv.pop(1)) if len(sys.argv) == 2 and sys.argv[1].endswith(".bsc") else None


def test_wave():
    return [math.sin(i * .079) * (.15 if i % 1023 else 2) + .025 for i in range(12000)]


def inspect(test, raw):
    test.assertLessEqual(len(raw), 8 * 1024 * 1024)
    marker, rate, takes, length, checksum = struct.unpack_from("<4sHHII", raw)
    test.assertEqual((marker, rate, takes, length), (b"BSC1", 24000, 16, len(raw) - 16))
    fnv = 2166136261
    for v in raw[16:]:
        fnv = (fnv ^ v) * 16777619 % 2**32
    test.assertEqual(fnv, checksum)
    pos = 16
    for group, expected in enumerate([3, 2, 3, 2, 2, 2, 2]):
        for variant in range(expected):
            category, index, length = struct.unpack_from("<HHI", raw, pos)
            test.assertEqual((category, index), (group, variant))
            test.assertTrue(6000 <= length <= 144000)
            pos += 8
            pcm = array.array("h")
            pcm.frombytes(raw[pos:pos + length * 2])
            if sys.byteorder != "little":
                pcm.byteswap()
            pos += length * 2
            test.assertEqual((pcm[0], pcm[-1]), (0, 0))
            test.assertLessEqual(max(map(abs, pcm)), 29491)
            rms = math.sqrt(sum(v * v for v in pcm) / len(pcm)) / 32768
            test.assertTrue(.06 < rms < .24, (group, variant, rms))
    test.assertEqual(pos, len(raw))


class StandPrep(unittest.TestCase):
    def test_synthetic_bank(self):
        inputs = {key: b"synthetic" for key in prep.SOURCES}
        with mock.patch.object(prep, "decode", return_value=test_wave()), contextlib.redirect_stdout(io.StringIO()):
            data, audition = prep.build("offline", inputs)
        inspect(self, data)
        with tempfile.TemporaryDirectory() as temp:
            out = Path(temp) / "takes.wav"
            prep.write(out, audition, True)
            with wave.open(str(out), "rb") as wav:
                self.assertEqual((wav.getnchannels(), wav.getsampwidth(), wav.getframerate()), (1, 2, 24000))
                self.assertEqual(wav.readframes(wav.getnframes()), audition)

    def test_reject_invalid(self):
        for data in [[0], [0.] * 6000, [1.] * 6000, [math.nan] * 6000, [math.inf] * 6000, [1.] * 144001]:
            with self.assertRaises(ValueError):
                prep.master(data, "rise")
        for name in ("//server/audio", r"\\server\audio", "https://invalid", ""):
            with self.assertRaises(ValueError):
                prep.local(name)

    def test_local_only(self):
        with tempfile.TemporaryDirectory() as temp:
            base = Path(temp)
            folder = base / "recordings"
            folder.mkdir()
            src = folder / "1.mp3"
            src.write_bytes(b"untouched")
            out = base / "Stand.bsc"
            out.write_bytes(b"old")
            with self.assertRaises(ValueError):
                prep.destination(folder / "new.bsc", ".bsc", folder)
            with self.assertRaises(ValueError):
                prep.destination(out.with_suffix(".mp3"), ".bsc", folder)
            with mock.patch.object(prep, "SOURCES", {1: ("artist", hashlib.sha256(b"wrong").hexdigest())}), \
                    mock.patch.object(prep, "decode") as decode, self.assertRaises(ValueError):
                prep.main(["--source", str(folder), "--output", str(out), "--ffmpeg", sys.executable])
            decode.assert_not_called()
            self.assertEqual(out.read_bytes(), b"old")
            self.assertEqual(src.read_bytes(), b"untouched")

    def test_demuxer(self):
        with mock.patch.object(prep.subprocess, "run") as run:
            run.return_value.returncode = 0
            run.return_value.stdout = struct.pack("<f", .25) * 24000
            pcm = prep.decode("ffmpeg", b"source", .1, 1.1, 2600)
        self.assertEqual((len(pcm), pcm[0]), (24000, .25))
        args = run.call_args.args[0]
        self.assertEqual(args[args.index("-protocol_whitelist") + 1], "pipe")
        self.assertEqual(args[args.index("-i") + 1], "pipe:0")
        self.assertEqual(args[args.index("-f") + 1], "mp3")
        self.assertEqual(run.call_args.kwargs["input"], b"source")
        self.assertNotIn("shell", run.call_args.kwargs)

    @unittest.skipUnless(LOCAL_BANK, "provide the compiled .bsc for the recording test")
    def test_compiled_bank(self):
        inspect(self, LOCAL_BANK.read_bytes())


if __name__ == "__main__":
    unittest.main()
