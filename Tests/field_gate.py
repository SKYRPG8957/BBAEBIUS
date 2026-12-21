"""Inspect the UE gate replay, including camera switches and the delay before combat."""
import re
import sys
from pathlib import Path


def check(path):
    log=(path/"Gate.log").read_text(encoding="utf8",errors="replace")
    if any(x in log for x in ("Fatal error:",": Error:","Ensure condition failed:")):
        raise ValueError("Gate replay crashed or logged an error")
    if "ARENA_GATE_END entered=1 stop=1" not in log or "LogExit: Exiting." not in log:
        raise ValueError("Incomplete gate replay")
    rows=[{k:float(v) for k,v in re.findall(r"(\w+)=(-?[.\d]+)",line)}
          for line in log.splitlines() if "GATE frame=" in line]
    if [r["frame"] for r in rows]!=[52,98,120,145,170,201,227,279,326]:
        raise ValueError("Unexpected gate replay")
    if rows[0]["x"]!=-114 or rows[0]["lift"] or rows[0]["outside"] or rows[-1]["lift"]!=4.54:
        raise ValueError("Bad endpoints")
    if rows[-1]["outside"]!=1 or rows[-1]["elapsed"]<2 or rows[-1]["rival"]>=-75:
        raise ValueError("Opponent did not engage")
    for i,r in enumerate(rows):
        if r["first"]!=int(i in (2,3)):
            raise ValueError("Wrong camera")
        if r["lift"]<2.30 and r["x"]>-108.5:
            raise ValueError("Walked through gate")
        if r["x"]<-105.8 and (r["elapsed"] or r["rival"]!=-75):
            raise ValueError("Combat started early")
        if i and any(r[k]<rows[i-1][k] for k in ("lift","outside","x","elapsed")):
            raise ValueError("Unexpected reversal")
        png=path/"Test"/"Saved"/f"Gate{int(r['frame'])}.png"
        if not png.is_file() or not png.read_bytes().startswith(b"\x89PNG\r\n\x1a\n"):
            raise ValueError(png)


if __name__=="__main__":
    check(Path(sys.argv[1]))
