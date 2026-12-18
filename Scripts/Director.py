"""Report assignments and prepare a handoff. Never reserve or publish on behalf of a worker."""
import argparse
import json
from pathlib import Path
import re
import sys

import Claim


def route(result):
    # Only an explicit allowance signal should be reported as exhausted.
    # Failed authentication and temporary network outages need their own diagnosis.
    if result is None:
        return "UNCHECKED"
    if isinstance(result, dict) and result.get("status") == "SUCCESS" and str(result.get("response", "")).strip():
        return "NEON"
    if isinstance(result, dict):
        result = {k: result[k] for k in ("error", "status", "code", "message", "reason") if k in result}
    if re.search(r"quota[_ -]?(?:exhausted|exceeded|limit|depleted)|(?:exceed(?:ed)?|exhausted) (?:your |the )?(?:current )?quota|usage limit reached|할당량.{0,16}(?:소진|초과)", str(result), re.I):
        return "GPT_QUOTA"
    return "GPT_UNAVAILABLE"


def report(board, plan, status):
    Claim.validate(board)
    if plan["round"] != board["round"] or set(plan["tasks"]) != set(Claim.JOBS):
        raise ValueError("Refresh the director plan for this generation")
    rows = []
    for seat, job in Claim.JOBS.items():
        record = board["claims"].get(seat, {})
        state = record.get("state", "open")
        rev = record.get("revision", "")
        if state == "review" and not re.fullmatch("[0-9a-f]{40}|[0-9a-f]{64}", rev):
            raise ValueError(f"{seat} review has no valid revision")
        rows.append((state, seat, rev, job["title"]))
    lines = [f'{board["round"]} | {status} | 배정은 Claim.py만 사용']
    if status.startswith("GPT_"):
        lines.append("검토 대기부터 확인한다. 총괄 권한은 Docs/DIRECTOR.md와 Lead.py status로 확인한다.")
        if status == "GPT_UNAVAILABLE":
            lines.append("네온 응답 오류. 할당량 소진 여부는 확인되지 않았다.")
    for group in ("review", "active", "open", "done"):
        for state, seat, rev, title in rows:
            if state == group:
                lines.append(f"{seat} {state:<6} {title} {rev}".rstrip())
                if state != "done":
                    lines.append("   #" + str(plan["tasks"][seat]["issue"]) + " " + plan["tasks"][seat]["check"])
    if any(row[0] == "open" for row in rows):
        lines.append("신규 참여자는 전용 main 복제본에서 python Scripts/Claim.py start 실행 후 확인된 한 건만 맡는다.")
    elif all(row[0] == "done" for row in rows):
        lines.append("현재 배정 완료. 다음 작업표 후보의 선행 조건과 통합 결과를 검토한다. 자동 전환 없음.")
    else:
        lines.append("빈 자리 없음. 기존 배정을 유지하고 검토·재현 결과를 #1에 남긴다.")
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--neon-result", type=Path, help="Local Neon JSON or error file. Its contents are never printed.")
    args = parser.parse_args()
    status = route(None)
    if args.neon_result:
        result = args.neon_result.read_text(encoding="utf-8-sig", errors="replace")
        try:
            payload = json.loads(result)
        except ValueError:
            payload = result
        status = route(payload) if payload is not None else "GPT_UNAVAILABLE"
    Claim.verify_origin()
    commit, board = Claim.read()
    plan = json.loads((Claim.ROOT / "Docs/Director.json").read_text(encoding="utf-8-sig"))
    print("team/queue " + commit)
    print(report(board, plan, status))


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, KeyError, TypeError) as exc:
        sys.exit(str(exc))
