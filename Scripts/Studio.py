"""Install published editing packs. No pushes, destructive updates, links or execution of downloaded code."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import zipfile

URL = "https://github.com/SKYRPG8957/BBAEBIUS.git"
INDEX = {
    "fbx": "2da8fe3eaa859615fa690f81e7608de87ea4ffc1af20fa87a9dcb68b57aeb998",
    "ue59": "73922d53b5d93bae9894d4c9a4a082bea71ae903c3fd02858987f817bdfc2cd8",
}


def digest(path):
    h = hashlib.sha256()
    with path.open("rb") as data:
        for buf in iter(lambda: data.read(1024*1024), b""):
            h.update(buf)
    return h.hexdigest()


def verified(src, pack, stage):
    data = (src / "Studio.json").read_bytes().replace(b"\r\n", b"\n")
    if hashlib.sha256(data).hexdigest() != INDEX[pack]:
        raise ValueError(f"{pack} manifest mismatch. Use the matching installer.")
    meta = json.loads(data)
    if meta["pack"] != pack or meta["version"] != 1:
        raise ValueError("Wrong pack")
    files = meta["files"]
    if pack == "ue59":
        with tempfile.TemporaryFile(dir=stage) as combined:
            for name, expected in sorted(meta["parts"].items()):
                part = src / name
                if digest(part) != expected:
                    raise ValueError("Damaged part " + name)
                with part.open("rb") as incoming:
                    shutil.copyfileobj(incoming, combined)
            combined.seek(0)
            with zipfile.ZipFile(combined) as z:
                if sorted(z.namelist()) != sorted(files):
                    raise ValueError("Unexpected archive entries")
                for name in files:
                    if z.getinfo(name).file_size != files[name]["size"]:
                        raise ValueError(name)
                    target = stage / name
                    target.parent.mkdir(parents=True, exist_ok=True)
                    with z.open(name) as incoming, target.open("xb") as out:
                        shutil.copyfileobj(incoming, out)
        src = stage
    result = {}
    for name, entry in files.items():
        file = src / name
        if not file.resolve().is_relative_to(src) or file.is_symlink():
            raise ValueError("Link in source " + name)
        if file.stat().st_size != entry["size"] or digest(file) != entry["sha256"]:
            raise ValueError("Damaged file " + name)
        result[name] = (file, entry["sha256"])
    print(pack, len(files), "files verified", flush=True)
    return result


def install(files, target):
    pending = []
    for name, (src, expected) in files.items():
        path = target / name
        if path.resolve() != path or not path.resolve().is_relative_to(target):
            raise ValueError("Unexpected destination " + name)
        if path.exists():
            if not path.is_file() or digest(path) != expected:
                raise ValueError("Preserving existing changes. Choose a fresh checkout. " + name)
        else:
            pending.append((src, path, expected))
    for src, path, expected in pending:
        path.parent.mkdir(parents=True, exist_ok=True)
        with src.open("rb") as incoming, path.open("xb") as out:
            shutil.copyfileobj(incoming, out)
        if digest(path) != expected:
            raise ValueError("Copy failed " + path.name)
    print(len(pending), "installed,", len(files)-len(pending), "unchanged")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("pack", choices=["fbx", "ue59", "all"])
    p.add_argument("project", type=Path, help="Separate checkout of BBAEBIUS, or new folder for FBX")
    p.add_argument("--cache", type=Path, help="Existing data clones in subfolders fbx and ue59")
    p.add_argument("--verify-only", action="store_true")
    args = p.parse_args()
    target = args.project.resolve()
    if args.pack != "fbx" and not (target / "BBAEBIUS.uproject").is_file():
        raise ValueError("Select the root of a UE project checkout.")
    packs = list(INDEX) if args.pack == "all" else [args.pack]
    files = {}
    with tempfile.TemporaryDirectory(prefix="arena-studio-") as folder:
        temp = Path(folder)
        for pack in packs:
            if args.cache:
                src = args.cache.resolve() / pack
            else:
                src = temp / pack
                subprocess.run(["git", "-c", "core.autocrlf=false", "clone", "--depth", "1",
                                "--single-branch", "--branch", "codex/studio-" + pack,
                                URL, str(src)], check=True)
            files.update(verified(src, pack, temp))
        if not args.verify_only:
            install(files, target)


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError, zipfile.BadZipFile, subprocess.CalledProcessError) as error:
        sys.exit(str(error))
