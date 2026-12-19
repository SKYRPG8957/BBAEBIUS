"""Describe an already verified team's ZIP and a standalone launcher.

The output is unsigned. Inspect it, then sign it with Sign.ps1 on the
publisher's computer. Never copy source archives or credentials to the feed.
"""
import argparse
import hashlib
from pathlib import Path
import re
import struct
import zipfile


def check(condition, message):
    if not condition:
        raise ValueError(message)


def digest(path):
    with path.open("rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


def create(a):
    for n in (a.serial, a.game_id, a.launcher_build, a.launcher_id):
        check(0 < n < 2**63, "Expected positive integer")
    check(0 < a.launcher.stat().st_size < 10_000_000, "Launcher size")
    check(a.launcher.name == "BBAEBIUS-Launcher.exe", "Unexpected launcher filename")
    m = re.fullmatch(r"BBAEBIUS-(MP[1-9][0-9]{1,6})-Win64\.zip", a.zip.name)
    check(m, "Release ZIP name")
    check(re.fullmatch(r"[1-9][0-9]{0,2}\.[0-9]{1,3}\.[0-9]{1,3}", a.version), "Expected a game version such as 1.0.0")
    sha = digest(a.zip)
    check(sha == a.sha256 and digest(a.launcher) == a.launcher_sha256, "Asset digest mismatch")
    lines = ["BBAEBIUS-WIN64/1",
             "\t".join(map(str, [a.serial, a.version, a.game_id, a.zip.stat().st_size,
                                  sha, "public" if a.public_game else "team"])),
             "\t".join(map(str, [a.launcher_build, a.launcher_id,
                                  a.launcher.stat().st_size, a.launcher_sha256]))]
    seen = set()
    previous = 0
    with zipfile.ZipFile(a.zip) as archive, a.zip.open("rb") as f:
        for item in sorted(archive.infolist(), key=lambda e: e.header_offset):
            check(item.filename.startswith("BBAEBIUS/"), "Unexpected archive root")
            path = item.filename[len("BBAEBIUS/"):]
            check(path.casefold() not in seen and item.header_offset >= previous, "Duplicate file")
            check(path and len(path) <= 180 and all(
                re.fullmatch(r"[a-zA-Z가-힣0-9._ +()\-]+", part) and part not in {".", ".."}
                and not part.endswith((" ", ".")) for part in path.split("/")), path)
            check(path == "Engine/Config/StagedBuild_BBAEBIUS.ini" or not any(p.casefold() in {
                "saved", ".git", "intermediate", "source", "config"} for p in path.split("/")), path)
            check((item.external_attr >> 16) & 0o170000 != 0o120000, "Link")
            check(item.compress_type in (0, 8) and not item.flag_bits & 1, "Encoding")
            seen.add(path.casefold())
            f.seek(item.header_offset)
            header = f.read(30)
            check(header[:4] == b"PK\x03\x04", "ZIP header")
            name_len, extra_len = struct.unpack_from("<HH", header, 26)
            check(f.read(name_len).decode("utf8") == item.filename, "ZIP filename")
            offset = f.tell() + extra_len
            previous = offset + item.compress_size
            check(previous <= archive.start_dir, "Payload exceeds file data")
            with archive.open(item) as data:
                content_hash = hashlib.file_digest(data, "sha256").hexdigest()
            lines.append("\t".join(map(str, [
                content_hash, item.file_size, offset, item.compress_size, item.compress_type, path])))
    check({"bbaebius.exe", "bbaebius/binaries/win64/bbaebius-win64-shipping.exe",
           "bbaebius/content/paks/bbaebius-windows.ucas", "build.txt"} <= seen,
          "Missing Windows release files")
    with a.output.open("x", encoding="utf8", newline="\n") as out:
        out.write("\n".join(lines) + "\n")
    print(f"{len(seen)} files, {m[1]}, {a.output}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    for key in ("zip", "launcher", "output"):
        parser.add_argument("--" + key, type=Path, required=True)
    for key in ("serial", "game-id", "launcher-build", "launcher-id"):
        parser.add_argument("--" + key, type=int, required=True)
    parser.add_argument("--sha256", required=True)
    parser.add_argument("--launcher-sha256", required=True)
    parser.add_argument("--version", required=True, type=str)
    parser.add_argument("--public-game", action="store_true",
                        help="Only for separately cleared public game builds.")
    create(parser.parse_args())
