"""One coordinator per round. Never change main, the worker queue or the checkout."""
import argparse
import json
import re
import secrets
import sys
import time

import Claim

REF = "refs/heads/codex/neon-lead"
FILE = "DirectorLease.json"
TTL = 1800


def read():
    if not Claim.git("ls-remote", "--heads", "origin", REF):
        return None, None
    track = "refs/remotes/origin/codex/neon-lead"
    Claim.git("fetch", "--no-tags", "--no-write-fetch-head", "origin", REF + ":" + track)
    parent = Claim.git("rev-parse", track)
    if Claim.git("ls-tree", "--name-only", parent) != FILE:
        raise ValueError("Unexpected coordinator branch. No write.")
    item = json.loads(Claim.git("show", parent + ":" + FILE))
    if (item["round"] != Claim.ROUND or type(item["epoch"]) is not int or item["epoch"] < 1
            or type(item["until"]) is not int or item["until"] < 0
            or not re.fullmatch(r"[a-f0-9]{24}", item["leader"])
            or not re.fullmatch(r"[a-f0-9]{40}|[a-f0-9]{64}", item["queue"])):
        raise ValueError("Unexpected coordinator record. No write.")
    return parent, item


def advance(item, action, leader, now, queue):
    active = item and item["until"] > now
    if action == "take":
        if active:
            raise ValueError("Already led. Keep the current assignment.")
        epoch = item["epoch"] + 1 if item else 1
    elif action in ("release", "renew"):
        if not active or item["leader"] != leader:
            raise ValueError("No current lease in this clone.")
        epoch = item["epoch"]
    else:
        raise ValueError("Unknown operation")
    return dict(round=Claim.ROUND, epoch=epoch, leader=leader, queue=queue,
                until=0 if action == "release" else now + TTL)


def publish(parent, item):
    data = (json.dumps(item, indent=2) + "\n").encode()
    blob = Claim.git("hash-object", "-w", "--stdin", data=data)
    tree = Claim.git("mktree", data=f"100644 blob {blob}\t{FILE}\n".encode())
    parents = ["-p", parent] if parent else []
    rev = Claim.git("commit-tree", tree, *parents, "-m", f"Director epoch {item['epoch']}", env=Claim.BOT)
    # Racing children are siblings. A regular fast-forward push can accept only one.
    Claim.git("push", "--porcelain", "--no-follow-tags", "origin", rev + ":" + REF)
    if read()[0] != rev:
        raise ValueError("Coordinator changed. Read status before publishing any decision.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("status", "take", "renew", "release"), nargs="?", default="status")
    action = parser.parse_args().action
    Claim.verify_origin()
    parent, item = read()
    local = Claim.config("leader")
    if action != "status":
        queue, _ = Claim.read()
        if action == "take":
            local = secrets.token_hex(12)
        item = advance(item, action, local, int(time.time()), queue)
        publish(parent, item)
        if action == "take":
            Claim.config("leader", local)
    seconds = item["until"] - int(time.time()) if item else 0
    if seconds <= 0:
        print("OPEN")
    else:
        print("MINE" if item["leader"] == local else "BUSY",
              "epoch", item["epoch"], "seconds", seconds, "queue", item["queue"])


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, KeyError, TypeError) as exc:
        sys.exit(str(exc))
