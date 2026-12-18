"""Resume an active job or advance to a fresh branch after submission. No scheduled service, PR, or game-branch push.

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
EXTRA = SPEC.get("backlog", {})
if set(EXTRA).intersection(SPEC["jobs"]):
    raise ValueError("Duplicate job code.")
CATALOG = json.loads((ROOT / "Docs/Workshop.json").read_text(encoding="utf-8-sig"))
WORKSHOP = CATALOG["workshop"]
JOBS = {**SPEC["jobs"], **EXTRA, **WORKSHOP}
if (len(JOBS) != len(SPEC["jobs"]) + len(EXTRA) + len(WORKSHOP) or
        CATALOG["round"] != SPEC["round"] or
        any(len({v[key].casefold() for v in JOBS.values()}) != len(JOBS) for key in ("module", "test"))):
    raise ValueError("Work list must match the round with unique codes, modules and tests.")
DELIVERY = "Docs/Production.json"
MANIFEST = json.loads((ROOT / DELIVERY).read_text(encoding="utf-8-sig"))
PRODUCTION = {}
BATCH_FILE = ROOT / "Docs/Checkpoint.json"
BATCH = json.loads(BATCH_FILE.read_text(encoding="utf-8-sig")) if BATCH_FILE.is_file() else {}
START_BRANCH = BATCH.get("branch", "main")
FOCUS = BATCH.get("jobs", {})
if BATCH:
    if (not re.fullmatch("codex/[a-z0-9-]+", START_BRANCH) or not FOCUS or
            set(FOCUS).intersection(JOBS) or
            any(not re.fullmatch("CP[A-Z0-9]{1,3}", k) or
                not re.fullmatch("[A-Z][A-Za-z0-9]{1,63}", v["module"]) or
                not re.fullmatch("[a-z][a-z0-9_]{1,63}", v["test"]) or
                not all(v.get(field) for field in ("title", "goal", "accept", "issue"))
                for k, v in FOCUS.items())):
        raise ValueError("Invalid checkpoint work list.")
    JOBS.update(FOCUS)
ROUND = SPEC["round"]
FILE = "Docs/Assignments.json"
QUEUE_BRANCH = "codex/checkpoint-queue-c923" if BATCH else "team/queue"
REF = "refs/heads/" + QUEUE_BRANCH
TRACK = "refs/remotes/origin/" + QUEUE_BRANCH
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


def refresh_manifest(base):
    # Read data only. A new batch can be appended while clients are still
    # working on an earlier release. Never execute code from the remote.
    latest = json.loads(git("show", base + ":" + DELIVERY))
    additions = latest["production"]
    if (latest["round"] != ROUND or MANIFEST["round"] != ROUND or not isinstance(additions, dict)
            or any(additions.get(k) != v for k, v in MANIFEST["production"].items())):
        fail("작업 사양이 바뀌었습니다. 최신 main의 Docs/TEAM.md를 확인하세요.")
    for key, task in additions.items():
        if (not re.fullmatch(r"[A-Z]{1,4}[12]", key)
                or not isinstance(task, dict)
                or not re.fullmatch(r"[A-Z][a-zA-Z0-9]{1,63}", task.get("module", ""))
                or not re.fullmatch(r"[a-z][a-z0-9_]{1,63}", task.get("test", ""))
                or any(not isinstance(task.get(k), str) or not task[k] for k in ("title", "goal", "accept"))
                or (key in JOBS and PRODUCTION.get(key) != task)):
            fail("Invalid or conflicting production entry. Queue untouched.")
    combined = {**JOBS, **additions}
    if any(len({v[k].casefold() for v in combined.values()}) != len(combined) for k in ("module", "test")):
        fail("Overlapping files in production list. Queue untouched.")
    PRODUCTION.update(additions)
    JOBS.update(additions)
    MANIFEST.update(latest)


class NoVacancy(ValueError):
    pass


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
        if job["state"] == "review" and not re.fullmatch("[0-9a-f]{40}|[0-9a-f]{64}", job.get("revision", "")):
            fail("Missing review commit for " + seat)
    return board


def unpack(board):
    # Older clients know the first eight keys and preserve other top-level fields.
    core = board.get("claims")
    extra = board.pop("backlog", {})
    workshop = board.pop("workshop", {})
    production = board.pop("production", {})
    if (not isinstance(core, dict) or not isinstance(extra, dict) or
            not isinstance(production, dict) or not set(production).issubset(PRODUCTION) or
            not isinstance(workshop, dict) or not set(workshop).issubset(WORKSHOP) or
            not set(core).issubset(SPEC["jobs"]) or not set(extra).issubset(EXTRA)):
        fail("작업 목록이 다릅니다. 최신 main의 Docs/TEAM.md를 확인하세요.")
    checkpoint = board.pop("checkpoint", {}) if BATCH else {}
    if not isinstance(checkpoint, dict) or not set(checkpoint).issubset(FOCUS):
        fail("Checkpoint assignments changed. Preserve your existing checkout.")
    board["claims"] = {**core, **extra, **workshop, **production, **checkpoint}
    return validate(board)


def pack(board):
    data = dict(validate(board))
    data["claims"] = {k: v for k, v in board["claims"].items() if k in SPEC["jobs"]}
    extra = {k: v for k, v in board["claims"].items() if k in EXTRA}
    if extra:
        data["backlog"] = extra
    workshop = {k: v for k, v in board["claims"].items() if k in WORKSHOP}
    if workshop:
        data["workshop"] = workshop
    production = {k: v for k, v in board["claims"].items() if k in PRODUCTION}
    if production:
        data["production"] = production
    if BATCH:
        data["checkpoint"] = {k: v for k, v in board["claims"].items() if k in FOCUS}
    return data


def read():
    git("fetch", "--no-tags", "--no-write-fetch-head", "origin", REF + ":" + TRACK)
    head = git("rev-parse", TRACK)
    return head, unpack(json.loads(git("show", head + ":" + FILE)))


def branch_for(seat, token):
    return "work/" + seat.lower() + "/" + ROUND + "-" + token[:10]


def job_paths(seat):
    job = JOBS[seat]
    return ["Source/BBAEBIUS/" + job["module"] + ".h",
            "Tests/" + job["test"] + ".cpp", "Docs/Jobs/" + job["module"] + ".md"]


def update(parent, board, seat, action):
    # Never use the developer's index or write the state file into their tree.
    content = (json.dumps(pack(board), ensure_ascii=False, indent=2) + "\n").encode()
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
    if value["state"] != "active":
        print("제출 완료", value.get("revision", ""))
        print("이 브랜치를 보존하고 연속 작업이면 지금 python Scripts/Claim.py next 를 실행하세요.")
        return
    if seat in FOCUS:
        print("중간저장본 후속 · 담당 이슈 #" + str(job["issue"]))
    if seat in WORKSHOP or seat in PRODUCTION:
        spec = CATALOG if seat in WORKSHOP else MANIFEST
        print("공통 제작 방식", spec["goal"])
        print("공통 검사", spec["accept"])
    print("구현 목표", job["goal"])
    print("통과 기준", job["accept"])
    print("담당 파일", *job_paths(seat), sep="\n  ")
    print("지금 구현하고 테스트하세요. 전송 후 연속 작업은 python Scripts/Claim.py finish, 한 건만 제출할 때는 review 를 실행하세요.")


def baseline_head():
    track = "refs/remotes/origin/" + START_BRANCH
    git("fetch", "--no-tags", "--no-write-fetch-head", "origin", "refs/heads/" + START_BRANCH + ":" + track)
    return git("rev-parse", track)


def holds(jobs, token):
    return next((s for s, v in jobs.items() if v["ticket"] == token), "")


def matches_remote(item, sha):
    return git("ls-remote", "origin", "refs/heads/" + item["branch"]).split()[:1] == [sha]


def can_leave(previous, base):
    if git("status", "--porcelain"):
        fail("변경 파일이 남아 있습니다. 먼저 현재 작업의 변경을 확인하세요. No switch.")
    branch = git("branch", "--show-current")
    head = git("rev-parse", "HEAD")
    if previous:
        if previous["state"] == "active":
            fail("현재 작업을 먼저 검토 대기에 올리세요.")
        revision = previous.get("revision", "")
        # A clean checkout may still contain unpushed commits.
        if branch == previous["branch"]:
            if head != revision:
                fail("현재 커밋이 제출본과 다릅니다. 추가 작업을 확인하세요.")
        elif branch not in (START_BRANCH, "") or head != base:
            fail("현재 브랜치가 제출본 또는 최신 main과 다릅니다.")
        local = git("rev-parse", "--verify", "refs/heads/" + previous["branch"], allow=True)
        if local and local != revision:
            fail("이전 작업의 로컬 브랜치에 다른 커밋이 있습니다. 먼저 확인하세요.")
        if previous["state"] == "review" and not matches_remote(previous, revision):
            fail("제출한 브랜치가 원격 검토본과 다릅니다. 먼저 확인하세요.")
    elif branch not in (START_BRANCH, "team/ue59", "") or head != base:
        fail("안내된 기준 브랜치의 깨끗한 전용 복제본에서 시작하세요.")


def bind(seat, item, previous):
    if item["state"] != "active":
        fail("이미 제출한 작업입니다. 연속 작업은 next 를 실행하세요.")
    target = item["branch"]
    if git("branch", "--show-current") != target:
        can_leave(previous, item["base"])
        git("switch", "--no-overwrite-ignore", "--no-track", "-c", target, item["base"])
    # Keep pending until all writes succeed, even across an interrupted switch.
    config("seat", seat)
    config("base", item["base"])
    config("ticket", item["ticket"])
    config("pending", "")
    describe(seat, item)


def reserve(jobs, supplied, choice, directive):
    current = config("ticket")
    prior = holds(jobs, current)
    pending = config("pending")
    old_seat = config("seat")
    if supplied and not re.fullmatch("[0-9a-f]{24}", supplied):
        fail("Expected a verified 24-digit connector ticket.")
    if pending and not re.fullmatch("[0-9a-f]{24}", pending):
        fail("Malformed pending ticket.")
    if not prior and old_seat and not holds(jobs, pending):
        fail("Lease no longer active. Do not continue editing.")
    previous = jobs.get(prior)
    if previous and previous["state"] == "active":
        if supplied and current != supplied:
            fail("이미 진행 중인 일이 있습니다. 기존 작업부터 제출하세요.")
        if git("branch", "--show-current") != previous["branch"] and old_seat:
            fail("진행 중인 작업 폴더를 확인하세요. " + previous["branch"])
        return bind(prior, previous, None)
    # An old failed first push used arena.ticket directly, without arena.seat.
    target = supplied or pending or (current if not old_seat and not prior else "")
    seat = holds(jobs, target)
    if seat:
        if supplied and pending and target != pending and holds(jobs, pending):
            fail("다른 예약이 대기 중입니다. 먼저 next 를 다시 실행하세요.")
        item = jobs[seat]
        if item["state"] != "active":
            fail("이미 제출한 작업입니다. 연속 작업은 next 를 실행하세요.")
        if git("branch", "--show-current") != item["branch"] and baseline_head() != item["base"]:
            # The reservation is durable. Fetch main for its history, keep the recorded base.
            git("rev-parse", "--verify", item["base"] + "^{commit}")
        config("pending", target)
        return bind(seat, item, previous)
    if supplied:
        fail("No confirmed reservation with that ticket.")
    base = baseline_head()
    refresh_manifest(base)
    if BATCH:
        if (directive.get("mode") != "checkpoint" or directive.get("accept_new") is not True or
                directive.get("base") != base or directive.get("branch") != START_BRANCH or
                json.loads(git("show", base + ":Docs/Checkpoint.json")) != BATCH):
            fail("기준 커밋 또는 신규 배정 상태가 바뀌었습니다. codex/checkpoint-queue-c923와 #1을 확인하세요.")
        if choice and choice not in FOCUS:
            fail("Unknown checkpoint job. Use status.")
        if choice and choice in jobs:
            fail("이미 배정된 작업입니다. status에서 빈 번호를 확인하세요.")
    seat = choice or next((s for s in (FOCUS or JOBS) if s not in jobs), "")
    if not seat:
        raise NoVacancy("All jobs already assigned. 빈 작업이 없습니다. 기존 브랜치를 보존했습니다.")
    can_leave(previous, base)
    if (json.loads(git("show", base + ":Docs/Jobs.json")) != SPEC or
            (seat in WORKSHOP and json.loads(git("show", base + ":Docs/Workshop.json")) != CATALOG)):
        fail("작업 목록이 갱신되었습니다. 최신 main의 Docs/TEAM.md에 따라 전환하세요.")
    token = target or secrets.token_hex(12)
    config("pending", token)
    jobs[seat] = dict(ticket=token, state="active", branch=branch_for(seat, token), base=base)
    return seat, token, previous


def run(action, supplied, choice=None):
    verify_origin()
    refresh_manifest(baseline_head())
    if action == "finish":
        # Review and reserve use two independent, acknowledged pushes. If
        # the connection drops between them, next recovers the same ticket.
        _, board = read()
        jobs = board["claims"]
        seat = holds(jobs, config("ticket"))
        if not seat or seat != config("seat"):
            fail("No verified current assignment. Use start or next.")
        item = jobs[seat]
        if item["state"] == "active":
            if git("rev-parse", "HEAD") == item["base"] and not git("status", "--porcelain"):
                if git("branch", "--show-current") != item["branch"]:
                    fail("Check the current branch before resuming.")
                return describe(seat, item)
            run("review", None)
        try:
            run("next", None)
        except NoVacancy as complete:
            print(complete)
        return
    if action == "status":
        _, board = read()
        if BATCH:
            print(START_BRANCH, board.get("directive", {}).get("base", "대기"), QUEUE_BRANCH)
        for key, job in (FOCUS or JOBS).items():
            entry = board["claims"].get(key, {})
            print(key, entry.get("state", "available"), job["title"], entry.get("branch", ""))
        return
    for attempt in range(32):
        parent, board = read()
        jobs = board["claims"]
        if action in ("start", "next", "bind"):
            result = reserve(jobs, supplied, choice, board.get("directive", {}))
            if not result:
                return
            seat, token, previous = result
        else:
            token = config("ticket")
            seat = holds(jobs, token)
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
                if not matches_remote(jobs[seat], sha):
                    fail("Remote feature branch does not yet match the reviewed commit.")
                if jobs[seat]["state"] == "review" and jobs[seat].get("revision") == sha:
                    return describe(seat, jobs[seat])
                jobs[seat].update(state="review", revision=sha)
            elif action == "release":
                if (jobs[seat]["state"] != "active" or git("status", "--porcelain") or
                        git("rev-parse", "HEAD") != jobs[seat]["base"]):
                    fail("Only an unused, clean assignment may be returned.")
                del jobs[seat]
        if not update(parent, board, seat, action):
            time.sleep(.02 + secrets.randbelow(250) / 1000 + attempt * .023)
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
        if action in ("start", "next"):
            return bind(seat, live, previous)
        if live["state"] != "review" or live.get("revision") != sha:
            fail("Review changed. Check the queue.")
        describe(seat, live)
        return
    fail("The queue is busy. Retry in this same checkout.")



def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=["status", "start", "next", "bind", "review", "finish", "release"])
    parser.add_argument("--ticket", help="Public reservation ID, only for the GitHub connector bind flow.")
    parser.add_argument("--job", type=str.upper, help="Choose one open checkpoint ID, such as CP1.")
    args = parser.parse_args()
    if args.job and (not BATCH or args.action not in ("start", "next")):
        fail("Only checkpoint start/next accepts --job.")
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
        run(args.action, args.ticket, args.job)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, KeyError) as error:
        print("Claim:", error, file=sys.stderr)
        sys.exit(2)
