"""Local bare origin: race for the same seat, then test review, next and frozen intake."""
import json
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def test(box):
    origin = box / "test.git"
    home = box / "준비"
    home.mkdir()
    env = dict(os.environ, ARENA_TEST_BARE_REPO=str(origin), GIT_AUTHOR_NAME="Team test",
               GIT_COMMITTER_NAME="Team test", GIT_AUTHOR_EMAIL="test@example.invalid",
               GIT_COMMITTER_EMAIL="test@example.invalid", PYTHONUTF8="1", GIT_CONFIG_GLOBAL=os.devnull,
               GIT_TERMINAL_PROMPT="0", GIT_CONFIG_NOSYSTEM="1")

    def cmd(directory, *args, want=True):
        p = subprocess.run(args, cwd=directory, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        text = p.stdout.decode("utf8", "replace").strip()
        if want is not None:
            assert (p.returncode == 0) == want, (args, p.returncode, text)
        return text

    def git(*args):
        return cmd(home, "git", *args)

    def claim(path, *args, want=True):
        return cmd(path, sys.executable, "-B", "Scripts/Claim.py", *args, want=want)

    def board():
        return json.loads(cmd(origin, "git", "show", "codex/checkpoint-queue-c923:Docs/Assignments.json"))

    git("init", "--object-format=sha256", "-b", "main")
    for f in ("Docs/Jobs.json", "Docs/Production.json", "Docs/Workshop.json", "Docs/Assignments.json",
              "Docs/Checkpoint.json", "Scripts/Claim.py"):
        (home/f).parent.mkdir(exist_ok=True)
        shutil.copy2(ROOT/f, home/f)
    git("add", ".")
    git("commit", "-qm", "old base")
    old = git("rev-parse", "HEAD")
    spec = json.loads((home/"Docs/Checkpoint.json").read_text(encoding="utf-8-sig"))
    start = spec["branch"]
    git("switch", "-c", start)
    git("commit", "--allow-empty", "-qm", "development base")
    base = git("rev-parse", "HEAD")
    git("switch", "-c", "codex/checkpoint-queue-c923", "main")
    live = home/"Docs/Assignments.json"
    data = json.loads(live.read_text(encoding="utf-8-sig"))
    data["claims"]["B1"] = dict(ticket="f"*24, branch="work/b1/arena-01-"+"f"*10, base=old,
                                revision=old, state="review")
    data["directive"] = dict(mode="checkpoint", accept_new=False, base=base, branch=start)
    data["checkpoint"] = {}
    data["retained"] = "unchanged"

    def publish():
        live.write_text(json.dumps(data), encoding="utf8")
        git("commit", "-qam", "test intake")

    publish()
    cmd(box, "git", "clone", "--bare", str(home), str(origin))
    paths = [box / f"클라이언트 {i}" for i in range(3)]
    for p in paths:
        cmd(box, "git", "clone", "--no-local", "--single-branch", "-b", start, str(origin), str(p))
    a, b, c = paths
    assert "CP1 available" in claim(a, "status")
    claim(a, "start", want=False)
    assert board() == data
    data["directive"]["accept_new"] = True
    publish()
    git("push", str(origin), "codex/checkpoint-queue-c923")
    with ThreadPoolExecutor(max_workers=2) as pool:
        out = list(pool.map(lambda p: claim(p, "start", "--job", "CP3", want=None), (a,b)))
    assert sum(reply.startswith("CP3 ") for reply in out) == 1, out
    if out[1].startswith("CP3 "):
        a,b = b,a
    assert claim(a, "next").startswith("CP3 ")
    assert claim(b, "start").startswith("CP1 ")
    assert claim(c, "start", "--job", "CPA").startswith("CPA ")
    assert board()["checkpoint"]["CP3"]["base"] == base
    assert cmd(a, "git", "rev-parse", "HEAD") == base
    paths = [line.strip() for line in claim(a, "start").splitlines() if line.startswith("  ")]
    assert len(paths) == 3
    for item in paths:
        (a/item).parent.mkdir(parents=True, exist_ok=True)
        (a/item).write_text("test", encoding="utf8")
    claim(a, "review", want=False)
    cmd(a, "git", "add", "--", *paths)
    cmd(a, "git", "commit", "-qm", "demo")
    claim(a, "review", want=False)
    cmd(a, "git", "push", "origin", "HEAD")
    submitted = cmd(a, "git", "rev-parse", "HEAD")
    done = claim(a, "finish")
    assert any(line.startswith("CP2 ") for line in done.splitlines()), done
    assert cmd(a, "git", "rev-parse", "HEAD") == base
    claim(c, "release")
    after = board()
    seats = after.pop("checkpoint")
    assert set(seats) == {"CP1", "CP2", "CP3"}
    assert seats["CP3"]["state"] == "review" and seats["CP3"]["revision"] == submitted
    data.pop("checkpoint")
    assert data == after
    assert cmd(origin, "git", "rev-parse", "main") == old
    print("PASS frozen intake, 3 clones, preferred/automatic, race, 3-file review, finish, release, main and old jobs preserved")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="bb-checkpoint-") as folder:
        test(Path(folder))
