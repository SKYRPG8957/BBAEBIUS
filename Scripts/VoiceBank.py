"""Build the local BVO1 voice bank from a UTF-8 cue sheet and PCM takes."""
from __future__ import annotations

import argparse
import array
import csv
from contextlib import nullcontext
import hashlib
import math
import operator
import os
from pathlib import Path
import re
import stat
import struct
import sys
import tempfile
import wave

PROJECT = Path(__file__).absolute().parents[1]
COLUMNS = ("id", "event", "speaker", "text", "file", "cooldown", "priority", "max_seconds")
HEADER = struct.Struct("<4sIII")
CUE = struct.Struct("<IIfIHHH")
RATE = 48000
MAX_ROWS = 2048
MAX_BYTES = 192 * 1024 * 1024
BASE_NAME = "Arena.vox"
EVENT = re.compile(r"[a-z0-9._-]{1,47}")
RESERVED = re.compile(r"CON|PRN|AUX|NUL|CONIN\$|CONOUT\$|(?:COM|LPT)[1-9¹²³]", re.I)
BAD_NAME = re.compile(r'[\x00-\x1f<>:"|?*]')


class Problem(ValueError):
    pass


def invalid_name(part):
    return (not part or part in (".", "..") or BAD_NAME.search(part) or part.endswith((" ", "."))
            or RESERVED.fullmatch(part.split(".")[0].rstrip()))


def checked_path(raw):
    """Never resolve a link before examining its directory entry."""
    path = Path(raw)
    if ".." in path.parts or path.drive.startswith(("\\", "//")):
        raise Problem(f"path 절대 네트워크 경로나 상위 경로는 사용할 수 없습니다. {path}")
    path = path.absolute()
    if any(invalid_name(part) for part in path.parts if part != path.anchor):
        raise Problem(f"path Windows에서 사용할 수 없는 경로입니다. {path}")
    for part in (*reversed(path.parents), path):
        try:
            info = part.lstat()
        except FileNotFoundError:
            break
        if stat.S_ISLNK(info.st_mode) or getattr(info, "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT:
            raise Problem(f"link 링크나 정션을 사용할 수 없습니다. {part}")
    return path


def output_path(project, raw):
    path = checked_path(raw)
    saved = checked_path(project / "Saved")
    if saved not in path.parents:
        raise Problem("output 생성물은 이 프로젝트의 Saved 아래에 저장하세요.")
    path.parent.mkdir(parents=True, exist_ok=True)
    return checked_path(path)


def directory(path):
    path = checked_path(path)
    if not path.is_dir():
        raise Problem(f"directory 폴더를 찾을 수 없습니다. {path}")
    return path


def relative_wav(name):
    # Accept both delimiters from Windows-authored spreadsheets, preserving
    # whitespace and Unicode in the component names.
    parts = name.replace("\\", "/").split("/")
    for part in parts:
        if invalid_name(part):
            raise Problem(f"path 허용되지 않는 상대 경로입니다. {name!r}")
    if Path(parts[-1]).suffix.lower() != ".wav":
        raise Problem(f"extension WAV 확장자가 필요합니다. {name!r}")
    return Path(*parts)


def recording(root, name):
    path = checked_path(root / relative_wav(name))
    if root not in path.parents:
        raise Problem(f"path 녹음 폴더 밖입니다. {name!r}")
    if not path.is_file():
        raise Problem(f"missing 녹음 파일을 찾을 수 없습니다. {name!r}")
    return path


def scan(root):
    todo, names = [root], []
    while todo:
        for child in todo.pop().iterdir():
            path = checked_path(child)
            if path.is_dir():
                todo.append(path)
            elif path.suffix.lower() == ".wav":
                name = path.relative_to(root).as_posix()
                recording(root, name)
                names.append(name)
                if len(names) > MAX_ROWS:
                    raise Problem("count WAV 파일은 최대 2048개입니다.")
    names.sort(key=lambda name: (name.casefold(), name))
    return [(i, f"take.{i:04d}", "", "", name, "", "", "") for i, name in enumerate(names, 1)]


def write_sheet(project, target, rows):
    path = output_path(project, target)
    if path.suffix.lower() != ".csv":
        raise Problem("extension 출력 양식에는 .csv를 사용하세요.")
    with path.open("x", encoding="utf-8-sig", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(COLUMNS)
        writer.writerows(rows)
    print(f"CSV {len(rows)}행  {path}")


def integer(raw, key, low, high):
    if not re.fullmatch(r"[0-9]{1,10}", raw) or not low <= int(raw) <= high:
        raise Problem(f"{key} {low}~{high}의 정수가 필요합니다.")
    return int(raw)


def number(raw, key):
    try:
        value = float(raw)
    except ValueError:
        raise Problem(f"{key} 초 단위 숫자가 필요합니다.") from None
    if not math.isfinite(value):
        raise Problem(f"{key} 유한한 숫자가 필요합니다.")
    return value


def parse(row):
    ident, event, speaker, text, name, cooldown, priority, limit = row
    ident = integer(ident, "id", 1, 65535)
    priority = integer(priority or "50", "priority", 1, 100)
    cooldown = number(cooldown or "8", "cooldown")
    limit = number(limit or "15", "max_seconds")
    if not 0 <= cooldown <= 600 or limit <= 0:
        raise Problem("range cooldown은 0~600초, max_seconds는 0보다 커야 합니다.")
    if not EVENT.fullmatch(event):
        raise Problem("event 영문 소문자·숫자·점·밑줄·붙임표로 1~47자를 사용하세요.")
    if not name and not text.strip():
        raise Problem("missing 빈 녹음에는 자막이 필요합니다.")
    fields = tuple(value.encode("utf-8") for value in (event, speaker, text))
    for value, size, key in zip(fields, (47, 63, 511), COLUMNS[1:4]):
        if len(value) > size or b"\x00" in value:
            raise Problem(f"{key} UTF-8 {size}바이트 이하이고 NUL이 없어야 합니다.")
    return ident, priority, cooldown, fields, name, limit


# 44.1 to 48 kHz has exactly 160 fractional phases. A normalized 24-tap
# windowed sinc keeps the DC level and avoids resetting phase at block edges.
RADIUS = 12


def kernel(phase):
    weights = []
    for i in range(1 - RADIUS, RADIUS + 1):
        angle = math.pi * (phase / 160 - i)
        sinc = math.sin(angle) / angle if angle else 1
        weights.append(sinc * (.5 + .5 * math.cos(angle / RADIUS)))
    total = sum(weights)
    return tuple(w / total for w in weights)


FILTER = tuple(kernel(i) for i in range(160))


def decode(raw, width, channels):
    if width == 3:
        src = [int.from_bytes(raw[i:i + 3], "little", signed=True) for i in range(0, len(raw), 3)]
    else:
        src = array.array("h" if width == 2 else "i")
        src.frombytes(raw)
        if sys.byteorder != "little":
            src.byteswap()
    full = 1 << (8 * width - 1)
    if max(src) == full - 1 or min(src) == -full:
        raise Problem("clipping 원본에 최대 진폭 샘플이 있습니다.")
    scale = channels * (full / 32768)
    if channels == 2:
        return [(a + b) / scale for a, b in zip(src[::2], src[1::2])]
    if width == 2:
        return src
    return [sample / scale for sample in src]


def convert(source, frames):
    """Read whole-second blocks, with overlapping filter support on both sides."""
    rate = source.getframerate()
    channels, width = source.getnchannels(), source.getsampwidth()
    total = source.getnframes()
    for start in range(0, total, rate):
        stop = min(total, start + rate)
        halo = RADIUS if rate != RATE else 0
        left, right = max(0, start - halo), min(total, stop + halo)
        source.setpos(left)
        raw = source.readframes(right - left + int(right == total))
        if len(raw) != (right - left) * width * channels:
            raise Problem("truncated WAV 데이터 길이와 헤더가 일치하지 않습니다.")
        samples = decode(raw, width, channels)
        if rate == RATE and width == 2 and channels == 1:
            yield samples
            continue
        output = array.array("h")
        if rate == RATE:
            converted = samples
        else:
            data = [samples[0]] * max(0, RADIUS - 1 - start) + list(samples) + [samples[-1]] * RADIUS
            offset = max(0, start - left - (RADIUS - 1))
            n = min(RATE, frames - start // rate * RATE)

            def interpolate(i):
                index, phase = divmod(i * 147, 160)
                base = index + offset
                return sum(map(operator.mul, FILTER[phase], data[base:base + RADIUS * 2]))

            converted = map(interpolate, range(n))
        for value in converted:
            if value < -32768 or value >= 32768:
                raise Problem("clipping 변환 도중 최대 진폭을 넘었습니다.")
            output.append(min(32767, round(value)))
        yield output


def audio_frames(source, limit):
    rate = source.getframerate()
    if (source.getcomptype() != "NONE" or rate not in (44100, RATE)
            or source.getnchannels() not in (1, 2) or source.getsampwidth() not in (2, 3, 4)):
        raise Problem("format WAV PCM 16/24/32비트, 모노·스테레오, 44.1/48kHz가 필요합니다.")
    count = source.getnframes()
    seconds = count / rate
    if count == 0:
        raise Problem("silence 빈 WAV입니다.")
    if seconds > limit:
        raise Problem(f"duration 녹음 {seconds:.3f}초가 제한 {limit:g}초를 넘습니다.")
    return (count * RATE + rate // 2) // rate


def write_audio(source, frames, sink):
    first = last = None
    count = 0
    digest = hashlib.sha256()
    for block in convert(source, frames):
        if max(block) >= 33 or min(block) <= -33:
            if first is None:
                first = count + next(i for i, x in enumerate(block) if abs(x) >= 33)
            last = count + len(block) - next(i for i, x in enumerate(reversed(block)) if abs(x) >= 33)
        count += len(block)
        if sys.byteorder != "little":
            block.byteswap()
        raw = block.tobytes()
        digest.update(raw)
        if sink:
            sink.write(raw)
    if count != frames:
        raise Problem("frames 변환 결과와 예상 프레임 수가 다릅니다.")
    if first is None:
        raise Problem("silence 모노 변환 후 전체가 무음에 가깝습니다.")
    return first / RATE, (count - last) / RATE, digest.digest()


def assemble(csv_path, root, sink, max_bytes=MAX_BYTES):
    ids, files, audio = set(), set(), {}
    count = total = errors = warnings = subtitles = 0
    size = HEADER.size
    if sink:
        sink.write(bytes(size))
    with csv_path.open("r", encoding="utf-8-sig", newline="") as stream:
        reader = csv.reader(stream, strict=True)
        if tuple(next(reader, ())) != COLUMNS:
            raise Problem("header 첫 줄은 " + ",".join(COLUMNS) + " 순서여야 합니다.")
        for row in reader:
            if not row or (len(row) == len(COLUMNS) and not any(row[1:5])):
                continue
            line = reader.line_num
            try:
                if len(row) != len(COLUMNS):
                    raise Problem("columns 열이 8개여야 합니다.")
                if count >= MAX_ROWS:
                    raise Problem("count 항목은 최대 2048개입니다.")
                ident, priority, cooldown, fields, name, limit = parse(row)
                if ident in ids:
                    raise Problem(f"duplicate-id 중복된 ID입니다. {ident}")
                ids.add(ident)
                path = recording(root, name) if name else None
                if path:
                    info = path.stat()
                    key = (info.st_dev, info.st_ino) if info.st_ino else str(path).casefold()
                    if key in files:
                        raise Problem(f"duplicate-file 이미 지정한 녹음입니다. {name}")
                    files.add(key)
                with (wave.open(str(path), "rb") if path else nullcontext()) as source:
                    frames = audio_frames(source, limit) if source else 0
                    lengths = tuple(map(len, fields))
                    next_size = size + CUE.size + sum(lengths) + frames * 2
                    if next_size > max_bytes:
                        raise Problem("size 메타데이터와 PCM 합계가 192MiB를 넘습니다.")
                    if sink:
                        sink.write(CUE.pack(ident, priority, cooldown, frames, *lengths))
                        sink.write(b"".join(fields))
                    if source:
                        head, tail, digest = write_audio(source, frames, sink)
                        if max(head, tail) >= .6:
                            warnings += 1
                            print(f"WARN {line} padding 앞 {head:.3f}초 뒤 {tail:.3f}초  {name}")
                        if digest in audio:
                            warnings += 1
                            print(f"WARN {line} duplicate-audio ID {audio[digest]}와 같은 PCM입니다. {name}")
                        audio[digest] = ident
                    else:
                        subtitles += 1
                count += 1
                total += frames
                size = next_size
            except (Problem, OSError, wave.Error, EOFError, struct.error) as exc:
                errors += 1
                if sink:
                    sink.seek(size)
                    sink.truncate()
                label = row[4] if len(row) > 4 else ""
                print(f"ERROR {line} {exc or 'format 손상된 WAV입니다.'}  ID={row[0]!r}  {label!r}", file=sys.stderr)
    if errors:
        raise Problem(f"failed 오류 {errors}건으로 뱅크를 변경하지 않았습니다.")
    if sink:
        if sink.tell() != size:
            raise Problem("size 기록한 길이가 예상과 다릅니다.")
        sink.seek(0)
        sink.write(HEADER.pack(b"BVO1", RATE, count, total))
    return f"entries={count} subtitle_only={subtitles} frames={total} bytes={size} warnings={warnings}"


def build(sheet, root, output):
    if output is None:
        print("OK", assemble(sheet, root, None))
        return
    if output.exists():
        if not output.is_file() or output.stat().st_nlink != 1:
            raise Problem("output 기존 출력은 일반 파일이어야 합니다.")
        with output.open("rb") as old:
            if old.read(4) != b"BVO1":
                raise Problem("output 기존 파일이 BVO1 뱅크가 아니므로 유지합니다.")
    temp = tempfile.NamedTemporaryFile(prefix=".voice-", suffix=".tmp", dir=output.parent, delete=False)
    try:
        with temp:
            report = assemble(sheet, root, temp)
            temp.flush()
            os.fsync(temp.fileno())
        os.replace(temp.name, checked_path(output))
        print(f"OK {report}  {output}")
    finally:
        Path(temp.name).unlink(missing_ok=True)


def main(argv=None, project=PROJECT):
    parser = argparse.ArgumentParser(description="BBAEBIUS 로컬 대사 녹음 준비")
    task = parser.add_mutually_exclusive_group(required=True)
    task.add_argument("--template", type=Path, metavar="CSV", help="300행의 새 빈 양식")
    task.add_argument("--scan", type=Path, metavar="DIR", help="WAV 파일명을 새 CSV로 수집")
    task.add_argument("--check", type=Path, metavar="CSV", help="기록 없이 원본과 자막 검사")
    task.add_argument("--build", type=Path, metavar="CSV", help="검사 후 Arena.vox 생성")
    parser.add_argument("--csv", type=Path, help="--scan으로 생성할 새 CSV")
    parser.add_argument("--root", type=Path, help="CSV 안에서 사용하는 녹음 폴더")
    parser.add_argument("--out-dir", type=Path, help="Saved 아래의 출력 폴더")
    args = parser.parse_args(argv)
    folder = args.out_dir or project / "Saved" / "Voice"
    try:
        if args.template:
            write_sheet(project, args.template, [[i] + [""] * 7 for i in range(1, 301)])
        elif args.scan:
            root = directory(args.scan)
            write_sheet(project, args.csv or folder / "takes.csv", scan(root))
            print(f"검사와 빌드에 --root \"{root}\"를 사용하세요.")
        else:
            sheet = checked_path(args.build or args.check)
            if sheet.suffix.lower() != ".csv" or not sheet.is_file():
                raise Problem("sheet 읽을 수 있는 CSV가 필요합니다.")
            root = directory(args.root or sheet.parent)
            output = output_path(project, folder / BASE_NAME) if args.build else None
            build(sheet, root, output)
        return 0
    except (OSError, ValueError, csv.Error) as exc:
        print(f"ERROR {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    for channel in (sys.stdout, sys.stderr):
        channel.reconfigure(encoding="utf-8", errors="backslashreplace")
    raise SystemExit(main())
