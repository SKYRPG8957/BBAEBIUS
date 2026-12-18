"""Private synthetic tests for the BVO1 cue sheet and audible data."""
import array
import contextlib
import csv
import io
import math
import os
from pathlib import Path
import stat
import struct
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest import mock
import wave

PROJECT = Path(__file__).absolute().parents[1]
sys.path.insert(0, str(PROJECT / "Scripts"))
import VoiceBank as bank


def synth(path, rate=48000, width=2, channels=1, duration=.18, pitch=196, lead=0, tail=0, inverse=False):
    # Windowed synthetic harmonics. No human recording or game asset.
    path.parent.mkdir(parents=True, exist_ok=True)
    frames = round(rate * duration)
    pad = bytes(width * channels)
    raw = bytearray(pad * round(rate * lead))
    for i in range(frames):
        angle = 2 * math.pi * pitch * i / rate
        env = min(1, i / (rate * .01), (frames - i) / (rate * .01))
        value = round((.25 * math.sin(angle) + .18 * math.sin(4 * angle)
                       + .09 * math.sin(7 * angle)) * env * (1 << (8 * width - 1)))
        raw.extend(value.to_bytes(width, "little", signed=True))
        if channels == 2:
            right = -value if inverse else value // 2
            raw.extend(right.to_bytes(width, "little", signed=True))
    raw.extend(pad * round(rate * tail))
    with wave.open(str(path), "wb") as dest:
        dest.setparams((channels, width, rate, 0, "NONE", "not compressed"))
        dest.writeframes(raw)


def read_bank(path):
    """Parse independently using only the runtime's documented byte layout."""
    blob = path.read_bytes()
    magic, rate, count, frames = struct.unpack_from("<4sIII", blob)
    assert magic == b"BVO1" and rate == 48000 and count <= 2048
    cues, offset = [], 16
    for _ in range(count):
        ident, priority, delay, n, a, b, c = struct.unpack_from("<IIfIHHH", blob, offset)
        offset += 22
        fields = []
        for size in (a, b, c):
            fields.append(blob[offset:offset + size].decode("utf-8"))
            offset += size
        samples = array.array("h", blob[offset:offset + 2 * n])
        if sys.byteorder != "little":
            samples.byteswap()
        offset += 2 * n
        cues.append((ident, priority, delay, *fields, samples))
    assert offset == len(blob) and sum(len(r[-1]) for r in cues) == frames
    return cues


class BankTest(unittest.TestCase):
    def setUp(self):
        folder = PROJECT / "Saved" / "Voice"
        folder.mkdir(parents=True, exist_ok=True)
        workspace = tempfile.TemporaryDirectory(dir=folder)
        self.addCleanup(workspace.cleanup)
        self.project = Path(workspace.name)
        self.root = self.project / "녹음 원본"
        self.root.mkdir()
        self.generated = self.project / "Saved" / "Voice"
        self.sheet = self.generated / "가상 대사.csv"
        self.out = self.generated / "Arena.vox"

    def cli(self, *args, ok=True):
        stdout, stderr = io.StringIO(), io.StringIO()
        with contextlib.redirect_stdout(stdout), contextlib.redirect_stderr(stderr):
            result = bank.main([str(x) for x in args], project=self.project)
        log = stdout.getvalue() + stderr.getvalue()
        self.assertEqual(result, 0 if ok else 1, log)
        return log

    def write(self, rows):
        self.generated.mkdir(parents=True, exist_ok=True)
        with self.sheet.open("w", encoding="utf-8-sig", newline="") as out:
            writer = csv.writer(out)
            writer.writerow(("id", "event", "speaker", "text", "file", "cooldown", "priority", "max_seconds"))
            writer.writerows(rows)

    def build(self, ok=True):
        return self.cli("--build", self.sheet, "--root", self.root, ok=ok)

    def test_template_scan_and_preserve(self):
        self.cli("--template", self.sheet)
        original = self.sheet.read_bytes()
        self.assertTrue(original.startswith(b"\xef\xbb\xbf"))
        self.assertEqual(len(original.decode("utf-8-sig").splitlines()), 301)
        self.cli("--template", self.sheet, ok=False)
        self.assertEqual(self.sheet.read_bytes(), original)
        self.build()
        self.assertEqual(self.out.read_bytes(), struct.pack("<4sIII", b"BVO1", 48000, 0, 0))
        first = self.root / "A 공백" / "원본, 하나.WAV"
        second = self.root / "B 공백" / "원본, 하나.WAV"
        synth(first)
        synth(second, pitch=211)
        takes = [first.read_bytes(), second.read_bytes()]
        scan = self.generated / "takes.csv"
        self.cli("--scan", self.root)
        with scan.open(encoding="utf-8-sig", newline="") as stream:
            rows = list(csv.DictReader(stream))
        self.assertEqual([r["file"] for r in rows], ["A 공백/원본, 하나.WAV", "B 공백/원본, 하나.WAV"])
        self.cli("--build", scan, "--root", self.root)
        self.assertEqual([r[3] for r in read_bank(self.out)], ["take.0001", "take.0002"])
        self.assertEqual([first.read_bytes(), second.read_bytes()], takes)

    def test_sparse_variants_and_caption(self):
        name = "두 번째/숨 고르기.wav"
        synth(self.root / name)
        text = '쉼표, "큰따옴표"\n자막 두 줄'
        self.write([[41, "test.urge", "화자", text, name.replace("/", "\\"), 0, 100, ""],
                    [2, "", "", "", "", "", "", ""],
                    [65535, "test.urge", "", "소리 없이", "", "", "", ""]])
        self.cli("--check", self.sheet, "--root", self.root)
        self.assertFalse(self.out.exists())
        self.build()
        rows = read_bank(self.out)
        self.assertEqual(rows[0][:-1], (41, 100, 0., "test.urge", "화자", text))
        self.assertEqual(rows[1][:-1], (65535, 50, 8., "test.urge", "", "소리 없이"))
        self.assertEqual([len(r[-1]) for r in rows], [8640, 0])

    def test_every_format(self):
        metadata = []
        for bits in [16, 24, 32]:
            for channels in [1, 2]:
                for rate in [44100, 48000]:
                    index = len(metadata) + 1
                    name = f"{bits}-{rate}-{channels}.wav"
                    synth(self.root / name, rate, bits // 8, channels, .04, 150 + index)
                    metadata.append([index, f"group.{index}", "", "", name, 3.25, 49, .04])
        self.write(metadata)
        self.build()
        rows = read_bank(self.out)
        self.assertEqual(len(rows), 12)
        for i, row in enumerate(rows):
            self.assertEqual(row[1:3], (49, 3.25))
            self.assertEqual(len(row[-1]), 1920)
            expected = 1 if "-1.wav" in metadata[i][4] else .75
            for sample in (480, 640, 800, 1280):
                angle = 2 * math.pi * (151 + i) * sample / 48000
                value = .25 * math.sin(angle) + .18 * math.sin(4 * angle) + .09 * math.sin(7 * angle)
                self.assertAlmostEqual(row[-1][sample], value * 32768 * expected, delta=2)

    def test_resampling_across_second(self):
        synth(self.root / "a.wav", 44100, 3, 2, 1.08)
        self.write([[9, "b", "", "", "a.wav", "", "", ""]])
        self.build()
        pcm = read_bank(self.out)[0][-1]
        self.assertEqual(len(pcm), 51840)
        for sample in range(47985, 48015):
            angle = 2 * math.pi * 196 * sample / 48000
            value = .25 * math.sin(angle) + .18 * math.sin(4 * angle) + .09 * math.sin(7 * angle)
            self.assertAlmostEqual(pcm[sample], value * 32768 * .75, delta=8)

    def test_padding_and_identical_audio(self):
        for name in ("a.wav", "b.wav"):
            synth(self.root / name, lead=.7, tail=.72)
        self.write([[1, "one", "", "", "a.wav", "", "", ""],
                    [2, "two", "", "", "b.wav", "", "", ""]])
        log = self.build()
        self.assertIn("padding", log)
        self.assertIn("duplicate-audio", log)
        self.assertEqual(len(read_bank(self.out)[0][-1]), round((.7 + .18 + .72) * 48000))

    def test_audio_errors_and_atomicity(self):
        self.write([[3, "safe", "", "이전 뱅크", "", "", "", ""]])
        self.build()
        previous = self.out.read_bytes()
        synth(self.root / "long.wav")
        synth(self.root / "cancel.wav", channels=2, inverse=True)
        synth(self.root / "rate.wav", rate=32000)
        for name, sample in (("quiet.wav", 0), ("clip.wav", 32767)):
            with wave.open(str(self.root / name), "wb") as w:
                w.setparams((2, 2, 48000, 0, "NONE", "not compressed"))
                w.writeframes(struct.pack("<hh", 0, sample) * 64)
        (self.root / "short.wav").write_bytes((self.root / "long.wav").read_bytes()[:-4])
        names = ["quiet.wav", "cancel.wav", "clip.wav", "missing.wav", "long.wav", "rate.wav", "short.wav"]
        self.write([[i, "a", "", "대체 자막", name, "", "", .1 if name == "long.wav" else ""]
                    for i, name in enumerate(names, 1)])
        log = self.build(ok=False)
        self.assertEqual(log.count("silence"), 2)
        for key in ("clipping", "missing", "duration", "format", "truncated"):
            self.assertIn(key, log)
        self.assertEqual(self.out.read_bytes(), previous)
        self.write([[4, "safe", "", "교체 중 실패", "", "", "", ""]])
        with mock.patch.object(bank.os, "replace", side_effect=PermissionError("busy")):
            self.assertIn("busy", self.build(ok=False))
        self.assertEqual(self.out.read_bytes(), previous)
        self.assertFalse(list(self.generated.glob(".voice-*.tmp")))

    def test_invalid_rows(self):
        synth(self.root / "same.wav")
        values = [[7, "valid", "", "", "same.wav", "", "", ""],
                  [7, "again", "", "중복", "", "", "", ""],
                  [9, "again", "", "", "same.wav", "", "", ""],
                  [0, "invalid.id", "", "가", "", "", "", ""],
                  [65536, "invalid.id", "", "가", "", "", "", ""],
                  [98, "missing.text", "", "", "", "", "", ""],
                  ["broken"]]
        for col, item in ((1, "UPPER"), (1, "a" * 48), (2, "가" * 22), (3, "가" * 171),
                          (3, "nul\x00"), (5, "-1"), (5, 601), (5, "nan"),
                          (6, 0), (6, 101), (7, 0), (7, "inf")):
            row = [100 + len(values), "test", "", "자막", "", "", "", ""]
            row[col] = item
            values.append(row)
        self.write(values)
        log = self.build(ok=False)
        for key in ("duplicate-id", "duplicate-file", "event", "speaker", "text", "columns", "range", "cooldown", "priority", "max_seconds"):
            self.assertIn(key, log)
        self.assertFalse(self.out.exists())
        self.sheet.write_bytes(b"not,our,header\n")
        self.assertIn("header", self.build(ok=False))

    def test_unsafe_names(self):
        names = ("/file.wav", r"C:\file.wav", "C:rel.wav", r"\\server\file.wav", "../file.wav",
                 r".\file.wav", r"nested\..\file.wav", "a.wav:alias.wav", "CON.wav", "a/wrong*.wav",
                 "child./file.wav", "a//b.wav", "b.mp3", "file.wav\x00")
        self.write([[i, "s", "", "", name, "", "", ""] for i, name in enumerate(names, 1)])
        log = self.build(ok=False)
        self.assertEqual(log.count("ERROR ") - 1, len(names))
        self.assertFalse(self.out.exists())
        outside = self.project / "Content" / "voices.csv"
        self.cli("--template", outside, ok=False)
        self.assertFalse(outside.exists())

    def test_link_and_reparse(self):
        outside = self.project / "outside"
        outside.mkdir()
        synth(outside / "a.wav")
        link = self.root / "link"
        try:
            link.symlink_to(outside, target_is_directory=True)
        except OSError:
            # Standard Windows accounts may lack MakeSymbolicLink rights.
            # Emulate the reparse attribute on a regular directory instead.
            link.mkdir()
        original = Path.lstat

        def marked(path, *args, **kwargs):
            if path == link:
                return SimpleNamespace(st_mode=stat.S_IFDIR, st_file_attributes=stat.FILE_ATTRIBUTE_REPARSE_POINT)
            return original(path, *args, **kwargs)

        self.write([[2, "event", "", "", "link/a.wav", "", "", ""]])
        if link.is_symlink():
            self.assertIn("link", self.build(ok=False))
            self.cli("--scan", self.root, ok=False)
        with mock.patch.object(Path, "lstat", marked):
            self.assertIn("link", self.build(ok=False))
            self.cli("--scan", self.root, ok=False)
        self.assertFalse(self.out.exists())

    def test_batch_of_300(self):
        for i in range(300):
            path = self.root / f"그룹 {i // 100}" / f"합성 {i:03d}.wav"
            synth(path, rate=(44100, 48000)[i % 2], width=2 + (i // 2) % 3,
                  channels=1 + (i // 6) % 2, duration=.02, pitch=143 + i)
        self.cli("--scan", self.root, "--csv", self.sheet)
        report = self.build()
        self.assertIn("entries=300", report)
        self.assertIn("warnings=0", report)
        cues = read_bank(self.out)
        self.assertEqual([r[0] for r in cues], list(range(1, 301)))
        self.assertEqual(sum(len(r[-1]) for r in cues), 300 * 960)

    def test_limits(self):
        self.write([[i, "event", "", "자막", "", "", "", ""] for i in range(1, 2049)])
        self.build()
        self.assertEqual(len(read_bank(self.out)), 2048)
        old = self.out.read_bytes()
        with self.sheet.open("a", encoding="utf-8", newline="") as stream:
            csv.writer(stream).writerow([2049, "event", "", "초과", "", "", "", ""])
        self.assertIn("count", self.build(ok=False))
        self.assertEqual(self.out.read_bytes(), old)
        self.write([[1, "event", "", "자막", "", "", "", ""]])
        with contextlib.redirect_stderr(io.StringIO()), self.assertRaises(bank.Problem):
            bank.assemble(self.sheet, self.root, None, max_bytes=16 + 22 + 5 + 5)
        self.assertEqual(bank.MAX_BYTES, 192 * 1024 * 1024)


if __name__ == "__main__":
    unittest.main()
