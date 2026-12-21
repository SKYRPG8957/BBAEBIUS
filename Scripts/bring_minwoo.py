"""Import only private UE runtime packages, keeping the mount point intact."""
from pathlib import Path
import argparse
import re
import hashlib
import shutil

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument("headland", type=Path, nargs="?",
                    default=root.parents[1]/"빼르세르크"/"Headland")
source = parser.parse_args().headland.resolve()/"Content"/"Headland"
out = root/"Content"/"Headland"
pending = ["Cast/Littoral41/SK_Minwoo", "Cast/G_Portrait29", "Cast/Portrait24/SKEL_Minwoo"]
pending.extend("Cast/Portrait24/A_Minwoo_"+name for name in ("idle","walk","jog","run"))
pending.extend("Cast/Littoral41/A_Minwoo_"+name for name in
               "attack attack2 attack3 hurt chop roll dash guard jump fall land".split())
found = {}
while pending:
    key = pending.pop()
    if key in found:
        continue
    if not key.startswith(("Cast/", "Surfaces/", "Sources/")):
        raise ValueError(key)
    path = source/(key+".uasset")
    if not path.exists():
        # Unreal serializes a trailing numeric FName suffix separately.
        matches = [p for p in path.parent.glob(path.stem+"_*.uasset")
                   if p.stem[len(path.stem)+1:].isdecimal()]
        if len(matches)!=1:
            raise ValueError((path, matches))
        path = matches[0]
        key = path.relative_to(source).with_suffix("").as_posix()
    if key in found:
        continue
    data = path.read_bytes()
    if data[:4] != bytes.fromhex("c1832a9e"):
        raise ValueError(f"Missing binary package {key}")
    found[key] = hashlib.sha256(data).hexdigest()
    pending.extend(p.decode("ascii") for p in re.findall(rb"/Game/Headland/([A-Za-z0-9_/]+)\x00", data))
for key, digest in sorted(found.items()):
    path = source/(key+".uasset")
    dest = out/(key+".uasset")
    if not dest.exists():
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(path, dest)
    if hashlib.sha256(dest.read_bytes()).hexdigest() != digest:
        raise RuntimeError(f"Local package differs, preserved {dest}")
print("Minwoo verified", len(found), "packages", sum((out/(k+".uasset")).stat().st_size for k in found)//1048576, "MiB")
