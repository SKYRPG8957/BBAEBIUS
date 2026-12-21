"""Validate an offscreen -ArenaViewTest run and its actual key transitions."""
from pathlib import Path
import re
import sys


def check(path):
    log=(path/"View.log").read_text(encoding="utf8",errors="replace")
    for error in ("Fatal error:",": Error:","Ensure condition failed:"):
        if error in log:
            raise ValueError(error)
    if "ARENA_VIEW_END" not in log or "LogExit: Exiting." not in log:
        raise ValueError("Incomplete view run")
    rows={}
    for line in log.splitlines():
        if "VIEW frame=" not in line:
            continue
        row={k:float(v) for k,v in re.findall(r"(\w+)=(-?[.\d]+)",line)}
        n=int(row["frame"])
        if n in rows or row["locked"]:
            raise ValueError(line)
        rows[n]=row
    expected={45:(0,1,248),53:(0,1,248),69:(0,1,248),
              88:(1,1,248),115:(1,1,248),146:(1,1,248),168:(1,1,248),
              178:(0,-1,248),198:(0,1,420),220:(0,1,248)}
    if rows.keys()!=expected.keys():
        raise ValueError("Missing checkpoints")
    for n,(first,side,dist) in expected.items():
        x=rows[n]
        if (x["first"],x["side"],x["distance"])!=(first,side,dist):
            raise ValueError((n,x))
        if x["yaw"]!=(1.21 if n in (115,146) else 0) or x["pitch"]!=(.44 if n>=146 else 0):
            raise ValueError("Unexpected camera rotation")
        if x["guard"]!=int(n in (53,69)) or (x["parry"]>0)!=(n==53):
            raise ValueError("Guard or parry failed")
        if x["lens"]!=(91 if first else 80):
            raise ValueError("Unexpected zoom")
        file=path/"Test"/"Saved"/f"View{n}.png"
        if file.stat().st_size<10000 or file.read_bytes()[:8]!=b"\x89PNG\r\n\x1a\n":
            raise ValueError(file)
    print("Player view passed 10 checkpoints, 4 modes, F guard and deflection timing, yaw, pitch and distance")
    print("VSM warnings",log.count("[VSM]"))


if __name__=="__main__":
    check(Path(sys.argv[1]))
