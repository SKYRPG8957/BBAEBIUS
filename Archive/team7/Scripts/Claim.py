"""Assign one UE job on demand. No scheduled service, PR, or game-branch push.

Start in a fresh dedicated checkout with a writable origin. A regular fast-forward
push to the queue serializes claims. Competing writers must read it again.
"""
import argparse
import json
import os
from pathlib import Path
import re
import secrets
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]
SPEC = json.loads((ROOT / "Docs/Jobs.json").read_text(encoding="utf-8-sig"))
JOBS = SPEC["jobs"]
ROUND = SPEC["round"]
FILE = "Docs/Assignments.json"
REF = "refs/heads/team/queue"
TRACK = "refs/remotes/origin/team/queue"
HOME = "SKYRPG8957/BBAEBIUS"
BOT = {"GIT_AUTHOR_NAME": "BBAEBIUS queue", "GIT_AUTHOR_EMAIL": "queue@example.invalid",
       "GIT_COMMITTER_NAME": "BBAEBIUS queue", "GIT_COMMITTER_EMAIL": "queue@example.invalid"}


def fail(reason):
    raise ValueError(reason)


def git(*args, data=None, env=None, allow=False):
    run = subprocess.run(["git", "-c", "core.quotepath=false", *args], cwd=ROOT,
                         env={**os.environ, **(env or {})}, input=data,
                         stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if run.returncode and not allow:
        fail(run.stderr.decode("utf-8", "replace").strip() or "Git failed: " + args[0])
    return run.stdout.decode("utf-8", "replace").rstrip("\n\r")


def config(name, value=None):
    if value is None:
        return git("config", "--local", "--get", "arena." + name, allow=True)
    return git("config", "--local", "arena." + name, value)


def verify_origin():
    urls = [git("remote", "get-url", "--all", "origin").splitlines(),
            git("remote", "get-url", "--push", "--all", "origin").splitlines()]
    if len(urls[0]) != 1 or urls[0] != urls[1]:
        fail("origin must have exactly one matching fetch/push destination")
    url = urls[0][0].removesuffix("/").removesuffix(".git")
    if url.casefold() in {(prefix + HOME).casefold() for prefix in
                          ("https://github.com/", "git@github.com:", "ssh://git@github.com/")}:
        return
    # Only a local, explicitly named test remote is accepted for offline rehearsal.
    simulation = os.environ.get("ARENA_TEST_BARE_REPO")
    if simulation and Path(simulation).resolve() == Path(urls[0][0]).resolve() and Path(simulation).is_dir():
        return
    fail("Unexpected origin. Check git remote -v before starting a session.")


def validate(board):
    if board.get("version") != 1 or board.get("round") != ROUND:
        fail("Queue generation differs from Docs/Jobs.json. Get the current project in a fresh folder.")
    claims = board.get("claims")
    if not isinstance(claims, dict) or not set(claims).issubset(JOBS):
        fail("Unexpected assignment keys. Queue untouched.")
    tickets = set()
    for seat, job in claims.items():
        token = job["ticket"]
        if not re.fullmatch(r"[0-9a-f]{24}", token) or token in tickets:
            fail("Malformed or duplicate assignment. Queue untouched.")
        tickets.add(token)
        if (job["state"] not in ("active", "review", "done") or
                job["branch"] != branch_for(seat, token) or
                not re.fullmatch("[0-9a-f]{40}|[0-9a-f]{64}", job["base"])):
            fail("Invalid job record for " + seat)
    return board


def read():
    git("fetch", "--no-tags", "--no-write-fetch-head", "origin", REF + ":" + TRACK)
    head = git("rev-parse", TRACK)
    return head, validate(json.loads(git("show", head + ":" + FILE)))


def branch_for(seat, token):
    return "work/" + seat.lower() + "/" + ROUND + "-" + token[:10]


def job_paths(seat):
    job = JOBS[seat]
    return ["Source/BBAEBIUS/" + job["module"] + ".h",
            "Tests/" + job["test"] + ".cpp", "Docs/Jobs/" + job["module"] + ".md"]


def update(parent, board, seat, action):
    # Never use the developer's index or write the state file into their tree.
    content = (json.dumps(validate(board), ensure_ascii=False, indent=2) + "\n").encode()
    blob = git("hash-object", "-w", "--stdin", data=content)
    with tempfile.TemporaryDirectory(prefix="bb-queue-") as tmp:
        env = {"GIT_INDEX_FILE": str(Path(tmp) / "index")}
        git("read-tree", parent, env=env)
        git("update-index", "--add", "--cacheinfo", "100644", blob, FILE, env=env)
        tree = git("write-tree", env=env)
    title = f"Queue {ROUND} {seat} {action}"
    commit = git("commit-tree", tree, "-p", parent, "-m", title, env=BOT)
    if git("diff", "--name-only", parent, commit) != FILE:
        fail("Queue commit scope error.")
    try:
        git("push", "--porcelain", "--no-follow-tags", "origin", commit + ":" + REF)
    except ValueError as err:
        # Only retry on a concurrent ref advance. Permission errors are actionable.
        latest, _ = read()
        if latest == parent:
            raise err
        return False
    return True


def describe(seat, value):
    job = JOBS[seat]
    print(seat, job["title"], value["state"])
    print(value["branch"], value["base"])
    print("구현 목표", job["goal"])
    print("통과 기준", job["accept"])
    print("담당 파일", *job_paths(seat), sep="\n  ")
    print("Docs/TEAM.md를 읽고 담당 기능과 독립 C++17 테스트를 지금 구현하세요.")


def bind(seat, value, token):
    if value["ticket"] != token:
        fail("Claim ticket does not match this checkout.")
    target = value["branch"]
    current = git("branch", "--show-current")
    if current != target:
        if git("status", "--porcelain") or git("rev-parse", "HEAD") != value["base"]:
            fail("Preserving local changes. Resume with the original clean base.")
        git("switch", "-c", target)
    config("seat", seat)
    config("base", value["base"])
    config("ticket", token)
    describe(seat, value)


def run(action, supplied):
    verify_origin()
    if action == "status":
        _, board = read()
        for key, job in JOBS.items():
            entry = board["claims"].get(key, {})
            print(key, entry.get("state", "available"), job["title"], entry.get("branch", ""))
        return
    if action == "start" and not config("ticket"):
        if config("seat") or git("status", "--porcelain"):
            fail("Use a clean, separate clone for each session. Existing work is safe.")
        if git("branch", "--show-current") not in ("main", "team/ue59"):
            fail("Start from main or team/ue59 in a new checkout.")
        # Persist first so a dropped network acknowledgement cannot consume two jobs.
        config("ticket", secrets.token_hex(12))
    token = supplied or config("ticket")
    if not re.fullmatch("[0-9a-f]{24}", token):
        fail("Missing local claim. Run start or bind with a verified ticket.")
    for attempt in range(24):
        parent, board = read()
        jobs = board["claims"]
        seat = next((s for s, v in jobs.items() if v["ticket"] == token), "")
        if action in ("start", "bind"):
            if seat:
                return bind(seat, jobs[seat], token)
            if action == "bind" or config("seat"):
                fail("Lease no longer active. Do not continue editing.")
            seat = next((s for s in JOBS if s not in jobs), "")
            if not seat:
                fail("All eight jobs are already assigned. Existing work was not changed.")
            if git("status", "--porcelain"):
                fail("Working files changed while claiming a task. No assignment made.")
            jobs[seat] = dict(ticket=token, state="active", branch=branch_for(seat, token),
                              base=git("rev-parse", "HEAD"))
        else:
            if not seat or config("seat") != seat or git("branch", "--show-current") != jobs[seat]["branch"]:
                fail("Checkout, branch and queue entry must agree.")
            if action == "review":
                if git("status", "--porcelain"):
                    fail("Commit the reviewed changes first.")
                files = set(git("diff", "--no-renames", "--name-only", jobs[seat]["base"], "HEAD").splitlines())
                if set(job_paths(seat)) != files:
                    fail("Include only the three assigned files before review.")
                if jobs[seat]["state"] == "done":
                    fail("Completed assignment.")
                sha = git("rev-parse", "HEAD")
                ref = "refs/heads/" + jobs[seat]["branch"]
                if git("ls-remote", "origin", ref).split()[:1] != [sha]:
                    fail("Remote feature branch does not yet match the reviewed commit.")
                jobs[seat].update(state="review", revision=sha)
            elif action == "release":
                if (jobs[seat]["state"] != "active" or git("status", "--porcelain") or
                        git("rev-parse", "HEAD") != jobs[seat]["base"]):
                    fail("Only an unused, clean assignment may be returned.")
                del jobs[seat]
        if not update(parent, board, seat, action):
            time.sleep(.02 + secrets.randbelow(200) / 1000 + attempt * .017)
            continue
        _, confirmed = read()
        live = confirmed["claims"].get(seat)
        if action == "release":
            if live and live["ticket"] == token:
                fail("Return was not confirmed.")
            print("Released", seat, "Retire this checkout.")
            return
        if not live or live["ticket"] != token:
            fail("Concurrent assignment changed. Inspect the queue before editing.")
        if action == "start":
            return bind(seat, live, token)
        describe(seat, live)
        return
    fail("The queue is busy. Retry in this same checkout.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=["status", "start", "bind", "review", "release"])
    parser.add_argument("--ticket", help="Public reservation ID, only for the GitHub connector bind flow.")
    args = parser.parse_args()
    if bool(args.ticket) != (args.action == "bind"):
        fail("Only bind accepts and requires a connector ticket.")
    # Fresh clones are the unit of isolation. Avoid simultaneous assignment from
    # a mistakenly shared folder. An OS lock is dropped if the process exits.
    lock = Path(git("rev-parse", "--absolute-git-dir")) / "arena-claim.lock"
    with lock.open("a+b") as handle:
        if os.name == "nt":
            import msvcrt
            handle.seek(0)
            msvcrt.locking(handle.fileno(), msvcrt.LK_NBLCK, 1)
        else:
            import fcntl
            fcntl.flock(handle.fileno(), fcntl.LOCK_EX | fcntl.LOCK_NB)
        run(args.action, args.ticket)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, KeyError) as error:
        print("Claim:", error, file=sys.stderr)
        sys.exit(2)
