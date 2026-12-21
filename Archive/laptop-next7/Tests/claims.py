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
    for f in ("Docs/Jobs.json", "Docs/Workshop.json", "Docs/Assignments.json", "Scripts/Claim.py"):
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
    assert session(clones[0]) == assigned[0]
    assert not git(clones[0], "status", "--porcelain")
    assert "Released" in session(clones[2], "release")
    assert session(clones[8]).split()[0] == assigned[2].split()[0]
    assert "no longer active" in session(clones[2], ok=False)
    print("8 unique active jobs. Release and active retries passed.", flush=True)

    def snapshot():
        return json.loads(git(origin, "show", "team/queue:Docs/Assignments.json"))

    def submit(i):
        path = clones[i]
        files = [s.strip() for s in assigned[i].splitlines() if s.startswith("  ")]
        assert len(files) == 3
        for rel in files:
            file = path / rel
            file.parent.mkdir(parents=True, exist_ok=True)
            file.write_text("sandbox\n")
        assert session(path, "next") == assigned[i]
        session(path, "review", ok=False)
        git(path, "add", "--", *files)
        git(path, "commit", "-qm", "job")
        session(path, "review", ok=False)
        git(path, "push", "origin", "HEAD")
        review = session(path, "review")
        assert "review" in review and "next" in review and "담당 파일" not in review
        return git(path, "branch", "--show-current"), git(path, "rev-parse", "HEAD")

    four = [0, 1, 3, 4]
    with ThreadPoolExecutor(max_workers=4) as pool:
        saved = list(pool.map(submit, four))
    before = snapshot()
    assert len(before["claims"]) == 8 and "backlog" not in before
    first = clones[0]
    tip = git(origin, "rev-parse", "team/queue")
    assert "review" in session(first, "review")
    session(first, "release", ok=False)
    (first / "untracked").write_text("preserve")
    session(first, "next", ok=False)
    assert (first / "untracked").read_text() == "preserve"
    (first / "untracked").unlink()
    assert git(origin, "rev-parse", "team/queue") == tip
    assert git(origin, "rev-parse", "main") == base
    # A real change to main must be used by every subsequent branch.
    (master / "version").write_text("new")
    git(master, "add", "version")
    git(master, "commit", "-qm", "new base")
    git(master, "push", str(origin), "main")
    latest = git(origin, "rev-parse", "main")
    git(first, "fetch", "--no-tags", "origin", "main")
    git(first, "switch", "--detach", "FETCH_HEAD")
    print("4 reviews, idempotent retry, clean tree and new main checks passed.", flush=True)
    with ThreadPoolExecutor(max_workers=4) as pool:
        more = list(pool.map(lambda i: session(clones[i], "start" if i % 2 else "next"), four))
    assert {r.split()[0] for r in more} == {"E1", "E2", "F1", "F2"}, more
    after = snapshot()
    assert after["claims"] == before["claims"] and len(after["backlog"]) == 4
    for i, (branch, sha), message in zip(four, saved, more):
        path = clones[i]
        assert git(path, "rev-parse", branch) == sha == git(origin, "rev-parse", branch)
        assert git(path, "rev-parse", "HEAD") == latest
        assert session(path, "next") == message
    # Simulate a dropped response to a successful remote write before switching.
    second = clones[1]
    lock = after["backlog"][more[1].split()[0]]
    previous = after["claims"][assigned[1].split()[0]]
    for key, value in (("seat", assigned[1].split()[0]), ("ticket", previous["ticket"]),
                       ("pending", lock["ticket"])):
        git(second, "config", "--local", "arena." + key, value)
    git(second, "switch", previous["branch"])
    # The branch has not yet been created at the simulated interruption.
    git(second, "branch", "-m", lock["branch"], "interrupted-empty-branch")
    assert session(second, "next") == more[1]
    assert snapshot() == after
    # A connector cannot bind an old submitted ticket or skip its active assignment.
    for token in (previous["ticket"], after["backlog"][more[0].split()[0]]["ticket"]):
        execute(second, sys.executable, "-X", "utf8", "Scripts/Claim.py", "bind", "--ticket", token, ok=False)
    assert snapshot() == after
    print("4 concurrent continuations and lost acknowledgement recovery passed.", flush=True)

    def change_queue(data):
        other = box / "queue"
        if not other.exists():
            git(box, "clone", "--no-local", "-b", "team/queue", str(origin), str(other))
        else:
            git(other, "pull", "--ff-only", "origin", "team/queue")
        (other / "Docs/Assignments.json").write_text(json.dumps(data))
        git(other, "commit", "-qam", "fixture")
        git(other, "push", "origin", "HEAD")

    extra = json.loads((master / "Docs/Jobs.json").read_text())["backlog"]
    for n, seat in enumerate(extra, 10):
        token = f"{n:024x}"
        after["backlog"].setdefault(seat, dict(ticket=token, state="active", base=latest,
                                             branch="work/" + seat.lower() + "/arena-01-" + token[:10]))
    after["backlog"][more[0].split()[0]].update(state="done", revision=latest)
    change_queue(after)
    waiting = {assigned[i].split()[0] for i in (5, 6)}
    old = snapshot()
    assert "Q1 available" in session(first, "status")
    # All original tasks are occupied. Continue over the section boundary.
    with ThreadPoolExecutor(max_workers=2) as pool:
        list(pool.map(submit, (5, 6)))
        next_up = list(pool.map(lambda i: session(clones[i], "next"), (5, 6)))
    assert {a.split()[0] for a in next_up} == {"Q1", "Q2"}
    assert all("Sand::Mesh" in a and "공통 검사" in a for a in next_up)
    after = snapshot()
    assert after["backlog"] == old["backlog"] and len(after["workshop"]) == 2
    for k, entry in old["claims"].items():
        if k not in waiting:
            assert after["claims"][k] == entry
    assert session(clones[5], "start") == next_up[0]
    print("Workshop handoff passed, old assignment sections preserved.", flush=True)
    workshop = json.loads((master / "Docs/Workshop.json").read_text())["workshop"]
    for n, seat in enumerate(workshop, 100):
        token = f"{n:024x}"
        after["workshop"].setdefault(seat, dict(ticket=token, state="active", base=latest,
                                              branch="work/" + seat.lower() + "/arena-01-" + token[:10]))
    change_queue(after)
    assert "already assigned" in session(first, "next", ok=False)
    assert snapshot() == after and git(origin, "rev-parse", "main") == latest
    assert "available" not in session(first, "status")
    print("QUEUE PASS 8 independent clients, 6 follow-up tasks, retries, handoff, full backlog and workshop and SHA-256 main preserved.")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="arena-queue-") as folder:
        test(Path(folder))
