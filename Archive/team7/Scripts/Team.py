"""Local collaboration for BBAEBIUS, Python 3.10+, no third-party modules.

Each session has an independent checkout, branch, UE build files and content.
No commands push, merge, discard edits, update another checkout or fetch URLs.
"""
from __future__ import annotations

import argparse
from collections import defaultdict
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
BOARD = json.loads((ROOT / "Docs/Seats.json").read_text(encoding="utf-8-sig"))
PRIVATE = ("Content/Headland", "Content/Field", "Content/BBAEBIUS/Generated", "ArtSource", "Plugins/RTX")
SKIP = {"intermediate", "saved", "deriveddatacache", "__pycache__", ".git"}
BINARY = {".umap", ".uasset", ".uexp", ".ubulk", ".blend", ".fbx", ".glb", ".psd", ".wav"}
RESTRICTED = {".key", ".pfx", ".pem", ".zip", ".bundle", ".7z", ".dll", ".exe", ".pdb", ".csv",
              ".parquet", ".bvh", ".safetensors", ".pt", ".onnx"}


def abort(message):
    raise ValueError(message)


def git(cwd: Path, *cmd: str, quiet=False) -> str:
    proc = subprocess.run(["git", "-c", "core.quotepath=false", *cmd], cwd=cwd,
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if proc.returncode and not quiet:
        abort(proc.stderr.decode("utf-8", "replace").strip() or "Git failed: " + cmd[0])
    return proc.stdout.decode("utf-8", "replace").rstrip("\r\n")


def top(path: Path) -> Path:
    return Path(git(path, "rev-parse", "--show-toplevel")).resolve()


def private_path(rel: str) -> bool:
    name = rel.casefold().replace("\\", "/")
    parts = Path(name).parts
    return (any(name == p.lower() or name.startswith(p.lower() + "/") for p in PRIVATE) or
            any(f in SKIP or f.startswith(".env") or f == "binaries" for f in parts) or
            Path(name).suffix in RESTRICTED or
            name in {"config/defaultcrypto.ini", "config/defaultencryption.ini"})


def files_z(output: str) -> set[str]:
    return {p for p in output.split("\0") if p}


def metadata(path: Path):
    root = top(path)
    slot = git(root, "config", "--local", "--get", "arena.seat", quiet=True)
    base = git(root, "config", "--local", "--get", "arena.base", quiet=True)
    branch = git(root, "branch", "--show-current")
    if slot not in BOARD or not re.fullmatch("[0-9a-f]{40,64}", base):
        abort(f"{root} 에서 세션 정보를 찾을 수 없습니다. Team.py init으로 만든 폴더를 지정하세요.")
    if not branch.startswith(f"work/{slot.lower()}/"):
        abort(f"예상한 세션 브랜치가 아닙니다. {slot} {branch}")
    git(root, "merge-base", "--is-ancestor", base, "HEAD")
    return root, slot, base, branch


def changed(root: Path, base: str) -> set[str]:
    # Include staged, unstaged, untracked, deleted and both sides of renames.
    return (files_z(git(root, "diff", "--no-renames", "--name-only", "-z", base, "--")) |
            files_z(git(root, "ls-files", "--others", "--exclude-standard", "-z")))


def audit(root: Path, base: str, head: str):
    # Examine all commits, including files committed and subsequently removed.
    names = files_z(git(root, "log", "--format=", "--no-renames", "--name-only", "-z", "-m",
                        f"{base}..{head}", "--"))
    blocked = [p for p in names if private_path(p)]
    if blocked:
        abort("공개 코드 전달에 부적합한 이력이 있습니다. " + ", ".join(sorted(blocked)[:8]))
    # A Git bundle does not include LFS objects. Refuse to send a dangling pointer.
    for path in names:
        if Path(path).suffix.casefold() in BINARY:
            abort("바이너리 변경은 에셋 담당자와 별도 전달하세요. " + path)
    summary = git(root, "rev-list", "--objects", "--no-object-names", f"{base}..{head}")
    for oid in summary.splitlines():
        if int(git(root, "cat-file", "-s", oid)) > 8 * 1024 * 1024:
            abort(f"8 MiB를 넘는 객체 {oid}가 있습니다. 코드는 에셋과 분리하세요.")
        if git(root, "cat-file", "-t", oid) == "blob":
            start = subprocess.run(["git", "cat-file", "blob", oid], cwd=root,
                                   stdout=subprocess.PIPE, check=True).stdout[:200]
            if start.startswith(b"version https://git-lfs.github.com/spec/"):
                abort("Git LFS 포인터는 오프라인 코드 묶음에 포함할 수 없습니다. " + oid)


def asset_files(kit: Path):
    if not (kit / "BBAEBIUS.uproject").is_file():
        abort("개발 자료를 푼 BBAEBIUS 폴더를 --kit에 지정하세요.")
    for prefix in PRIVATE:
        start = kit / prefix
        if not start.is_dir():
            continue
        for base, dirs, names in os.walk(start, followlinks=False):
            here = Path(base)
            dirs[:] = sorted(d for d in dirs if d.casefold() not in SKIP)
            if not here.resolve().is_relative_to(kit) or here.is_symlink():
                abort(f"외부 폴더 연결은 복사하지 않습니다. {here}")
            for name in sorted(names):
                f = here / name
                if f.suffix.lower() in {".tmp", ".log", ".pyc", ".pdb"}:
                    continue
                if not f.resolve().is_relative_to(kit) or f.is_symlink():
                    abort(f"외부 파일 연결은 복사하지 않습니다. {f}")
                yield f, f.relative_to(kit)


def digest(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(2**20), b""):
            h.update(chunk)
    return h.hexdigest()


def install(root: Path, kit: Path):
    kit = kit.resolve(strict=True)
    if root == kit or root.is_relative_to(kit) or kit.is_relative_to(root):
        abort("원본과 사본의 폴더를 분리하세요.")
    # No links: an editor saving one asset cannot mutate a sibling session.
    manifest = list(asset_files(kit))
    if not manifest:
        abort("비공개 개발 자료가 비어 있습니다.")
    for src, rel in manifest:
        path = root / rel
        if not path.resolve().is_relative_to(root) or path.is_symlink():
            abort("세션 경계를 벗어나는 경로입니다. " + str(rel))
        if path.exists() and (not path.is_file() or digest(path) != digest(src)):
            abort("기존 파일을 덮어쓰지 않습니다. " + str(rel))
    copied = 0
    for src, rel in manifest:
        path = root / rel
        if not path.exists():
            path.parent.mkdir(parents=True, exist_ok=True)
            with path.open("xb") as to, src.open("rb") as data:
                while chunk := data.read(2**20):
                    to.write(chunk)
            copied += 1
        if digest(src) != digest(path):
            abort("사본 검증 실패 " + str(rel))
    print(f"개인 에셋 {copied}개 복사, {len(manifest)}개 SHA-256 검증 완료")


def init(args):
    slot = args.seat.upper()
    if not re.fullmatch("[a-z0-9][a-z0-9-]{0,44}", args.topic):
        abort("작업 이름은 영문 소문자, 숫자, 하이픈 1~45자로 지정하세요.")
    src = args.source.resolve(strict=True)
    dst = args.dest.resolve()
    if dst.exists() or (src.is_dir() and dst.is_relative_to(src)):
        abort("기존 폴더 바깥에 새 세션 경로를 지정하세요.")
    if src.is_dir() and git(src, "status", "--porcelain"):
        abort("원본에 아직 커밋하지 않은 변경이 있습니다. 검증한 기준 커밋을 사용하세요.")
    git(ROOT, "check-ref-format", "--branch", args.start)
    dst.parent.mkdir(parents=True, exist_ok=True)
    git(ROOT, "clone", "--no-local", "--origin", "seed", "--branch", args.start, "--",
        str(src), str(dst))
    base = git(dst, "rev-parse", "HEAD")
    proj = json.loads((dst / "BBAEBIUS.uproject").read_text(encoding="utf-8-sig"))
    if proj.get("EngineAssociation") != "5.9":
        abort("기준 브랜치의 엔진이 UE 5.9가 아닙니다.")
    branch = f"work/{slot.lower()}/{args.topic}"
    git(dst, "switch", "-c", branch)
    git(dst, "config", "--local", "arena.seat", slot)
    git(dst, "config", "--local", "arena.base", base)
    git(dst, "remote", "remove", "seed")
    print(f"{slot} {BOARD[slot]['task']}  {dst}\n{branch}  {base}")
    if args.kit:
        install(dst, args.kit)
    else:
        print("소스 전용 세션입니다. UE 실행 시 assets 명령으로 팀 자료를 복사하세요.")


def check(args):
    holders = defaultdict(list)
    bases, slots = set(), set()
    failed = False
    for path in args.paths:
        root, slot, base, branch = metadata(path)
        names = changed(root, base)
        print(f"{slot} {branch} [{base[:10]}]  {len(names)}개 파일")
        if slot in slots:
            print("동일한 자리 번호를 여러 번 썼습니다. " + slot)
            failed = True
        slots.add(slot)
        bases.add(base)
        for name in sorted(names):
            holders[name.casefold()].append((name, slot))
            if private_path(name):
                print(f"  전달 제외 대상이 Git에 포함됨  {name}")
                failed = True
            owners = [key for key, row in BOARD.items()
                      if any(name.casefold() == p.casefold() or
                             (p.endswith("/") and name.casefold().startswith(p.casefold()))
                             for p in row.get("files", []))]
            if owners and slot not in owners:
                print(f"  담당자 협의  {name}  {','.join(owners)}")
                failed |= args.strict
            if Path(name).suffix.lower() in BINARY:
                print(f"  원본 잠금 확인  {name}")
    if len(bases) > 1:
        print("세션별 기준 커밋이 다릅니다. 통합 전에 기준 버전을 확인하세요.")
        failed = True
    for items in sorted(holders.values()):
        if len(items) > 1:
            print("동시 수정  " + items[0][0] + "  " + ", ".join(i[1] for i in items))
            failed = True
    if failed:
        abort("작업표와 겹치는 경로를 확인하세요.")


def send(args):
    root, slot, base, branch = metadata(args.path)
    out = args.file.resolve()
    if out.exists() or out.is_relative_to(root) or out.suffix.lower() != ".bundle":
        abort("체크아웃 바깥에 존재하지 않는 .bundle 파일을 지정하세요.")
    if git(root, "status", "--porcelain"):
        abort("커밋하지 않은 변경이 남았습니다. 전달 전 직접 검토하세요.")
    if git(root, "rev-parse", "HEAD") == base:
        abort("전달할 커밋이 없습니다.")
    audit(root, base, "HEAD")
    git(root, "diff", "--check", base, "HEAD")
    out.parent.mkdir(parents=True, exist_ok=True)
    git(root, "bundle", "create", str(out), "refs/heads/" + branch, "^" + base)
    git(root, "bundle", "verify", str(out))
    print(f"{slot}  {branch}  {out}\nSHA256 {digest(out)}")


def inspect(args):
    root, _, base, _ = metadata(args.path)
    bundle = args.file.resolve(strict=True)
    git(root, "bundle", "verify", str(bundle))
    heads = git(root, "bundle", "list-heads", str(bundle)).splitlines()
    if len(heads) != 1 or not re.fullmatch(r"[0-9a-f]{40,64} refs/heads/work/[a-d][12]/[a-z0-9-]{1,45}", heads[0]):
        abort("세션 브랜치 하나가 든 작업 묶음이 필요합니다.")
    oid, ref = heads[0].split()
    target = "refs/remotes/inbox/" + ref.removeprefix("refs/heads/work/") + "-" + oid[:12]
    git(root, "-c", "fetch.fsckObjects=true", "fetch", "--no-tags", "--no-write-fetch-head",
        str(bundle), ref + ":" + target)
    if git(root, "rev-parse", target) != oid:
        abort("참조가 예상한 커밋과 일치하지 않습니다.")
    git(root, "merge-base", "--is-ancestor", base, target)
    audit(root, base, target)
    here = git(root, "merge-base", "HEAD", target)
    incoming = files_z(git(root, "diff", "--no-renames", "--name-only", "-z", here, target))
    existing = {n.casefold() for n in changed(root, here)}
    collisions = sorted(n for n in incoming if n.casefold() in existing)
    print(git(root, "diff", "--stat", here, target))
    print("검토용 참조  " + target)
    if collisions:
        abort("같은 파일을 수정했습니다. " + ", ".join(collisions))
    print("겹치는 파일 없음. 자동으로 병합하지 않았습니다.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="mode", required=True)
    p = sub.add_parser("init", help="Create a new independent session from a local reference or a release bundle.")
    p.add_argument("seat", type=str.upper, choices=tuple(BOARD))
    p.add_argument("topic")
    p.add_argument("dest", type=Path)
    p.add_argument("--source", type=Path, required=True)
    p.add_argument("--start", default="team/ue59")
    p.add_argument("--kit", type=Path)
    p.set_defaults(run=init)
    p = sub.add_parser("assets", help="Install missing private assets in an existing session.")
    p.add_argument("kit", type=Path)
    p.add_argument("--path", type=Path, default=Path.cwd())
    p.set_defaults(run=lambda args: install(metadata(args.path)[0], args.kit))
    p = sub.add_parser("check", help="Check local session overlap without changing files.")
    p.add_argument("paths", type=Path, nargs="*", default=[Path.cwd()])
    p.add_argument("--strict", action="store_true", help="Treat ownership deviations as errors.")
    p.set_defaults(run=check)
    for label, command in (("handoff", send), ("inspect", inspect)):
        p = sub.add_parser(label)
        p.add_argument("file", type=Path)
        p.add_argument("--path", type=Path, default=Path.cwd())
        p.set_defaults(run=command)
    args = parser.parse_args()
    args.run(args)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        print("Team:", exc, file=sys.stderr)
        sys.exit(2)
