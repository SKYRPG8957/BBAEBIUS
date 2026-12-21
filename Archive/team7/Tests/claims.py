"""Eight real clones competing for the same queue. No network or user edits."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import json
import os
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def execute(directory, *command, ok=True):
    action = subprocess.run(command, cwd=directory, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    out = action.stdout.decode("utf8", "replace").strip()
    if (action.returncode == 0) != ok:
        raise AssertionError((directory.name, command, action.returncode, out[-500:]))
    return out


def git(where, *cmd):
    return execute(where, "git", *cmd)


def session(where, mode="start", ok=True):
    return execute(where, sys.executable, "-X", "utf8", "Scripts/Claim.py", mode, ok=ok)


def test(box):
    origin = box / "remote.git"
    master = box / "base"
    master.mkdir()
    global env
    env = dict(os.environ, ARENA_TEST_BARE_REPO=str(origin), GIT_AUTHOR_NAME="TeamRehearsal",
               GIT_AUTHOR_EMAIL="seat@example.invalid", GIT_COMMITTER_NAME="TeamRehearsal",
               GIT_COMMITTER_EMAIL="seat@example.invalid", GIT_CONFIG_GLOBAL=os.devnull,
               GIT_TERMINAL_PROMPT="0", GIT_CONFIG_NOSYSTEM="1")
    git(master, "init", "--object-format=sha256", "-b", "main")
    for f in ("Docs/Jobs.json", "Docs/Assignments.json", "Scripts/Claim.py"):
        (master / f).parent.mkdir(exist_ok=True)
        shutil.copy2(ROOT / f, master / f)
    git(master, "add", ".")
    git(master, "commit", "-qm", "seed")
    git(master, "branch", "team/queue")
    git(box, "clone", "--bare", str(master), str(origin))
    base = git(origin, "rev-parse", "main")
    clones = [box / f"노트북 {n}" for n in range(9)]
    with ThreadPoolExecutor(max_workers=8) as pool:
        list(pool.map(lambda path: git(box, "clone", "--no-local", "--single-branch",
                                        str(origin), str(path)), clones))
        print("9 clones ready. Starting simultaneous claims.", flush=True)
        assigned = list(pool.map(session, clones[:8]))
    ids = {text.split()[0] for text in assigned}
    assert ids == {a + b for a in "ABCD" for b in "12"}, assigned
    assert git(origin, "rev-parse", "main") == base
    assert git(origin, "diff", "--name-only", "main", "team/queue") == "Docs/Assignments.json"
    assert "already assigned" in session(clones[8], ok=False)
    assert session(clones[0]) == assigned[0]
    assert not git(clones[0], "status", "--porcelain")
    assert "Released" in session(clones[2], "release")
    assert session(clones[8]).split()[0] == assigned[2].split()[0]
    assert "no longer active" in session(clones[2], ok=False)
    first = clones[0]
    for rel in [s.strip() for s in assigned[0].splitlines() if s.startswith("  ")]:
        file = first / rel
        file.parent.mkdir(parents=True, exist_ok=True)
        file.write_text("sandbox\n")
    session(first, "review", ok=False)
    git(first, "add", ".")
    git(first, "commit", "-qm", "job")
    session(first, "review", ok=False)
    git(first, "push", "origin", "HEAD")
    assert "review" in session(first, "review")
    session(first, "release", ok=False)
    snapshot = json.loads(git(origin, "show", "team/queue:Docs/Assignments.json"))
    assert len(snapshot["claims"]) == 8
    assert git(origin, "rev-parse", "main") == base
    print("QUEUE PASS 8 unique concurrent claims, retry, full queue, one return, review check, SHA-256 main preserved.")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="arena-queue-") as folder:
        test(Path(folder))
