"""Report the separation of the lance from the skinned horse-root samples."""
import argparse
from pathlib import Path
import re
from blade_trials import analyze


def report(path,strict):
    log=path.read_text(encoding="utf8",errors="replace")
    trials=list(analyze(log))
    total=buried=touch=0
    worst=0.
    for case in range(16,24):
        block=log.split(f"TRIAL id={case} target=")[1].split("TRIAL_RESULT")[0]
        rows=[tuple(map(float,row)) for row in re.findall(
            r"LANCE_CHECK t=([.0-9]+) skinGap=([.\d-]+) inside=([.0-9]+) shaft=([.\d-]+)",block)]
        if len(rows)<18 or not all(a[0]>b[0] for a,b in zip(rows,rows[1:])):
            raise ValueError(f"Missing motion or non-monotonic samples in trial {case}")
        total+=len(rows)
        buried+=sum(d>0 for _,_,d,_ in rows)
        touch+=sum(gap<0 for _,gap,_,_ in rows)
        depth=max(d for _,_,d,_ in rows)
        worst=max(worst,depth)
        print(f"trial={case} target={trials[case][4]} hit={trials[case][5]} "
              f"min_gap={min(r[1] for r in rows):.2f}cm max_depth={depth:.2f}cm")
    print(f"{total} frames, overlaps={touch}, axis_inside={buried}, max_depth={worst:.2f}cm")
    if strict and (buried or touch or any(row[5]=="miss" for row in trials[16:])):
        raise ValueError("Check horse clearance and combat reach")


if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("path",type=Path)
    parser.add_argument("--strict",action="store_true")
    args=parser.parse_args()
    report(args.path,args.strict)
