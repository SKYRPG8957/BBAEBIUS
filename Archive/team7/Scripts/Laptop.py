"""Bootstrap two independent BBAEBIUS session folders on one laptop."""
from pathlib import Path
from shutil import which
import argparse
import sys

import Team

HOME = Team.ROOT
BUNDLE = HOME / "BBAEBIUS-UE59.bundle"


def run():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--person", type=str.upper, choices=list("ABCD"))
    p.add_argument("--root", type=Path, default=Path.home() / "Arena")
    p.add_argument("--kit", type=Path)
    p.add_argument("--check", action="store_true")
    args = p.parse_args()
    if not which("git"):
        raise ValueError("Git for Windows 설치 후 창을 다시 여세요. https://git-scm.com/downloads/win")
    if not BUNDLE.is_file():
        raise ValueError("팀 시작 ZIP 전체를 압축 해제한 뒤 실행하세요. 기준 bundle이 없습니다.")
    record = (HOME / "BASE.txt").read_text(encoding="ascii").strip().split()
    if len(record) != 2 or Team.digest(BUNDLE) != record[1]:
        raise ValueError("기준 파일이 손상되었습니다. 원본 팀 시작 ZIP을 확인하세요.")
    for person in "ABCD":
        print(f" {person}    {Team.BOARD[person+'1']['task']}  /  {Team.BOARD[person+'2']['task']}")
    selected = args.person or input("\n담당 문자 A, B, C, D 중 하나를 입력하세요 > ").strip().upper()
    if selected not in list("ABCD"):
        raise ValueError("A, B, C, D 중 한 글자를 입력하세요.")
    paths = []
    for index in (1, 2):
        seat = f"{selected}{index}"
        folder = args.root.resolve() / seat
        paths.append(folder)
        if folder.exists():
            git_root, existing, base, branch = Team.metadata(folder)
            if git_root != folder or existing != seat or base != record[0]:
                raise ValueError(f"기존 프로젝트 버전 또는 담당이 다릅니다. 덮어쓰지 않았습니다. {folder}")
            print(f"기존 작업 유지  {branch}")
        elif args.check:
            raise ValueError(f"아직 없는 폴더  {folder}")
        else:
            Team.init(argparse.Namespace(seat=seat, topic="start", dest=folder, source=BUNDLE,
                                         start="team/ue59", kit=None))
        if args.kit and not args.check:
            Team.install(folder, args.kit)
    Team.check(argparse.Namespace(paths=paths, strict=False))
    print("\n준비 완료. 두 폴더를 각각 별도의 로컬 프로젝트로 여세요.")
    for folder in paths:
        print(f"  {folder.name}    {folder}")
    print("\n첫 지시문 예시")
    print("  git branch --show-current로 내 담당 번호를 확인해. AGENTS.md와 Docs/TEAM.md,")
    print("  Docs/Seats.json을 읽고 현재 폴더에서만 내 담당 작업을 해. 다른 세션의 파일과")
    print("  공통 파일은 먼저 협의해. 변경 목록과 테스트 결과를 남기고 자동 푸시하지 마.")
    print("\n실제 작업 내용도 한 줄로 덧붙이세요. 합치는 순서는 Docs/TEAM.md를 참고하세요.")


if __name__ == "__main__":
    try:
        run()
    except (OSError, ValueError) as exc:
        print("준비 중단  " + str(exc), file=sys.stderr)
        sys.exit(2)
