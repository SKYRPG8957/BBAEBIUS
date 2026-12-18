"""Run #11's isolated model against the exact public inputs. Never edit the game."""
from hashlib import sha256
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
FIELD = "65c4e8b4ac6c76cf0ea1f886ad6a3a051e591d3b9251dacd62f2e5cc3f0c797d"
FOLEY = "b24f2930687fd73b0bdc484faaba89aa77628b5ab5e5aefa22a35673385fdee4"
ENTRY = "ef9f34d8d6c323b0536e30ea49abb7e36b6c3eb6409ab29b88cd3d02a375c402"


def get(commit, path):
    try:
        return subprocess.check_output(["git", "show", commit + ":" + path], cwd=ROOT)
    except subprocess.CalledProcessError as exc:
        raise SystemExit("Missing public input. Fetch the three refs listed in Docs/ControlsHandoff.md.") from exc


def run(tmp):
    for file in (HERE / "Reference").iterdir():
        if file.suffix in {".h", ".inl"}:
            (tmp / file.name).write_bytes(file.read_bytes())
    for header in ("ReadOpponent.h", "Response.h", "Fold.inl", "BraceTrace.inl"):
        (tmp / header).write_bytes(get(FIELD, "Source/BBAEBIUS/" + header))
    for header in ("Balance.inl", "Response.inl"):
        (tmp / header).write_bytes(get(ENTRY, "Source/BBAEBIUS/" + header))
    (tmp / "Entry.h").write_bytes(get(ENTRY, "Source/Studio/Prologue/Entry.h"))
    bank = get(FOLEY, "Source/Studio/Foley/Close.fol")
    if sha256(bank).hexdigest() != "b3903b005cc874691c19b1b864072289dc7bf777d529df49ae079b4596f77dbd":
        raise SystemExit("Unexpected Close.fol")
    (tmp / "Close.fol").write_bytes(bank)
    view = get(ENTRY, "Tests/player_view.cpp")
    include = b'"../Source/BBAEBIUS/Duel.h"'
    if view.count(include) != 1:
        raise SystemExit("Unrecognized player view fixture")
    (tmp / "player_view.cpp").write_bytes(view.replace(include, b'"Duel.h"'))
    cases = {
        "entry_trace": [],
        "player_view": [],
        "riposte": [],
        "close_combat": ["Close.fol"],
        "buckler": ["Close.fol", "contact.pcm"],
        "support_sides": [],
        "field_graze": [],
    }
    for name, args in cases.items():
        cpp = (tmp if name == "player_view" else HERE) / (name + ".cpp")
        exe = tmp / (name + (".exe" if os.name == "nt" else ""))
        subprocess.run([os.environ.get("CXX", "g++"), "-std=c++17", "-Wall", "-Wextra",
                        "-O2", "-I", str(tmp), str(cpp), "-o", str(exe)],
                       cwd=tmp, check=True, timeout=180)
        subprocess.run([str(exe), *args], cwd=tmp, check=True, timeout=60)
        print("PASS", name, flush=True)


if __name__ == "__main__":
    with TemporaryDirectory(prefix="controls-") as work:
        run(Path(work))
