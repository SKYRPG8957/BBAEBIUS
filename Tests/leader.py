"""Exercise the handoff using only a temporary local bare remote."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import os
import shutil
import sys
import tempfile

import claims

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "Scripts"))
import Lead


def lead(where, action):
    return claims.execute(where, sys.executable, "-B", "Scripts/Lead.py", action)


def compete(where):
    try:
        lead(where, "take")
        return True
    except AssertionError:
        return False


def test(box):
    origin = box / "remote.git"
    master = box / "base"
    master.mkdir()
    claims.env = dict(os.environ, ARENA_TEST_BARE_REPO=str(origin), GIT_AUTHOR_NAME="Team",
                      GIT_AUTHOR_EMAIL="team@example.invalid", GIT_COMMITTER_NAME="Team",
                      GIT_COMMITTER_EMAIL="team@example.invalid", GIT_CONFIG_GLOBAL=os.devnull,
                      GIT_TERMINAL_PROMPT="0", GIT_CONFIG_NOSYSTEM="1")
    git = claims.git
    git(master, "init", "--object-format=sha256", "-b", "main")
    for f in ("Docs/Jobs.json", "Docs/Assignments.json", "Scripts/Claim.py", "Scripts/Lead.py"):
        (master / f).parent.mkdir(exist_ok=True)
        shutil.copy2(ROOT / f, master / f)
    git(master, "add", ".")
    git(master, "commit", "-qm", "seed")
    git(master, "branch", "team/queue")
    git(box, "clone", "--bare", str(master), str(origin))
    base = git(origin, "rev-parse", "main")
    clones = [box / f"director {n}" for n in range(4)]
    with ThreadPoolExecutor(max_workers=4) as pool:
        list(pool.map(lambda path: git(box, "clone", "--no-local", str(origin), str(path)), clones))
        for epoch in (1, 2):
            results = list(pool.map(compete, clones))
            assert sum(results) == 1, results
            winner = clones[results.index(True)]
            loser = clones[results.index(False)]
            assert lead(winner, "status").startswith(f"MINE epoch {epoch} ")
            assert lead(loser, "status").startswith("BUSY ")
            for action in ("renew", "release"):
                claims.execute(loser, sys.executable, "-B", "Scripts/Lead.py", action, ok=False)
            assert lead(winner, "renew").startswith(f"MINE epoch {epoch} ")
            assert lead(winner, "release") == "OPEN"
            assert git(winner, "status", "--porcelain") == ""
    assert git(origin, "rev-parse", "team/queue") == git(origin, "rev-parse", "main") == base
    old = Lead.advance(None, "take", "a"*24, 1, base)
    new = Lead.advance(old, "take", "b"*24, 1 + Lead.TTL, base)
    assert new["epoch"] == 2
    try:
        Lead.advance(old, "renew", old["leader"], 1 + Lead.TTL, base)
    except ValueError:
        pass
    else:
        raise AssertionError("Expired leader renewed")
    print("PASS 4 clones, 2 handoffs, stale writes rejected, queue and main unchanged")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="leader-") as directory:
        test(Path(directory))
