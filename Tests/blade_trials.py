"""Read the field team's 24 native blade trials. Misses remain misses."""
import csv
from pathlib import Path
import re
import sys

REGIONS = ("chest", "arm", "leg", "head")


def analyze(log):
    chunks = re.split(r"TRIAL id=(\d+) target=(\d+) far=(\d+) mount=(\d+)", log)
    if len(chunks) != 1+24*5 or "STUDY_END cases=24" not in chunks[-1]:
        raise ValueError("Expected 24 complete trials")
    for case in range(24):
        start = 1+case*5
        number, aim, far, mounted = map(int, chunks[start:start+4])
        section = chunks[start+4]
        if (number, aim, far, mounted) != (case, case%4, int(case>=16 or case%8<4), int(case>=16)):
            raise ValueError(f"Unexpected setup {case}")
        results = re.findall(r"TRIAL_RESULT id=(\d+) contact=(\d+) selected=(\d+) region=(-?\d+) bone=(-?\d+) lost=([\d.]+)", section)
        if len(results) != 1 or int(results[0][0]) != case:
            raise ValueError(f"Missing or repeated result {case}")
        _, connected, selected, _, _, loss = results[0]
        if int(selected)!=aim:
            raise ValueError(f"Target changed in {case}")
        touches = re.findall(r"BLADE_TOUCH fighter=0 n=\d+ part=(\d+) goal=(\d+) bone=(-?\d+) guard=(\d+) speed=([.\d]+)",section)
        if len(touches)>1 or (float(loss)>0 and not touches):
            raise ValueError(f"Invalid damage in {case}")
        outcome, speed, joint = "miss", "", ""
        if touches:
            part, goal, joint, shield, speed = touches[0]
            if int(goal)!=aim:
                raise ValueError(f"Aim disagrees in {case}")
            outcome = "shield" if int(shield) else REGIONS[int(part)]
        kind = "thrust" if 8<=case<16 or case>=20 else "cut"
        yield (case,kind,"horse" if mounted else "foot",1.95 if mounted else 1.98 if far else 1.54,
               REGIONS[aim],outcome,joint,speed,loss,connected)


if __name__ == "__main__":
    path=Path(sys.argv[1])
    rows=list(analyze(path.read_text(encoding="utf8",errors="replace")))
    with path.with_suffix(".csv").open("w",encoding="utf8",newline="") as out:
        writer=csv.writer(out)
        writer.writerow(("case","attack","stance","start_m","aim","result","bone","speed_m_s","damage","connected_at_60"))
        writer.writerows(rows)
    for k in range(0,24,4):
        print(*rows[k][1:4],"chest/arm/leg/head ->",*(row[5] for row in rows[k:k+4]))
    print("contacts",sum(r[5]!="miss" for r in rows),"matched",sum(r[5]==r[4] for r in rows))
