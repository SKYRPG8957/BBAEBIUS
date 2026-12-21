"""Offline rehearsal on ephemeral clones, no access to user branches or remotes."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
CLI = ROOT / "Scripts/Team.py"


def run(cwd, *cmd, ok=True):
    r = subprocess.run(list(map(str, cmd)), cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    text = r.stdout.decode("utf-8", errors="replace")
    assert (r.returncode == 0) == ok, (r.returncode, cmd, text)
    return text.strip()


def git(cwd, *args):
    return run(cwd, "git", "-c", "user.name=Offline Test", "-c", "user.email=offline@example.invalid",
               "-c", "commit.gpgsign=false", *args)


def team(cwd, *args, ok=True):
    return run(cwd, sys.executable, "-X", "utf8", CLI, *args, ok=ok)


def commit(root, label, name, data):
    f = root / name
    f.parent.mkdir(exist_ok=True, parents=True)
    f.write_text(data, encoding="utf8")
    git(root, "add", "--", name)
    git(root, "commit", "-qm", label)


def test(tmp):
    starter = tmp / "start"
    starter.mkdir()
    git(starter, "init", "-b", "team/ue59")
    commit(starter, "engine", "BBAEBIUS.uproject", '{"EngineAssociation":"5.9"}\n')
    commit(starter, "ignored", ".gitignore", "/Content/Field/\n")
    commit(starter, "base", "Source/BBAEBIUS/Duel.h", "round 0\n")
    seed = tmp / "game.bundle"
    git(starter, "bundle", "create", seed, "team/ue59")
    board = json.loads((ROOT / "Docs/Seats.json").read_text(encoding="utf-8-sig"))
    assert len(board) == 8
    sessions = {}
    for slot in board:
        here = tmp / f"콜로세움 {slot}"
        sessions[slot] = here
        team(tmp, "init", slot, "season-1", here, "--source", seed)
        assert git(here, "branch", "--show-current") == f"work/{slot.lower()}/season-1"
        assert not git(here, "remote")
    a, b, c = [sessions[k] for k in ("A1", "B1", "B2")]
    team(tmp, "init", "A1", "test", a, "--source", seed, ok=False)
    team(tmp, "check", *sessions.values(), "--strict")
    kit = starter / "Content/Field"
    kit.mkdir(parents=True)
    face = kit / "Heads.bin"
    face.write_bytes(b"AAA")
    team(b, "assets", starter)
    team(c, "assets", starter)
    local = c / "Content/Field/Heads.bin"
    local.write_bytes(b"changed")
    team(c, "assets", starter, ok=False)
    assert face.read_bytes() == (b / "Content/Field/Heads.bin").read_bytes() == b"AAA"
    assert local.read_bytes() == b"changed"
    commit(b, "combat", "Source/BBAEBIUS/Duel.h", "round B1\n")
    (c / "Source/BBAEBIUS/Duel.h").write_text("other")
    assert "동시 수정" in team(tmp, "check", b, c, ok=False)
    team(c, "handoff", tmp / "draft.bundle", ok=False)
    payload = tmp / "B1.bundle"
    team(b, "handoff", payload)
    team(b, "handoff", payload, ok=False)
    head = git(a, "rev-parse", "HEAD")
    team(a, "inspect", payload)
    assert git(a, "rev-parse", "HEAD") == head
    assert "같은 파일" in team(c, "inspect", payload, ok=False)
    assert (c / "Source/BBAEBIUS/Duel.h").read_text() == "other"
    # A local dry run of the integrator's explicit merge in a sandbox.
    ref = git(a, "for-each-ref", "--format=%(refname)", "refs/remotes/inbox")
    git(a, "merge", "--no-ff", "-m", "test integration", ref)
    assert (a / "Source/BBAEBIUS/Duel.h").read_text() == "round B1\n"
    commit(b, "unsafe", "ArtSource/notes.txt", "private")
    git(b, "rm", "ArtSource/notes.txt")
    git(b, "commit", "-qm", "undo")
    team(b, "handoff", tmp / "secret.bundle", ok=False)
    assert not (tmp / "secret.bundle").exists()
    print("TEAM PASS: 8 isolated branches, asset integrity, overlapping edits, private history, offline inbox and merge")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="arena-team-") as box:
        test(Path(box))
