"""Validate the development -ArenaViewTest after capture and tuning."""
import math
from pathlib import Path
import re
import sys

s=Path(sys.argv[1]).read_text(encoding='utf-8-sig',errors='replace')
samples=re.findall(r'ARENA_TURN frame=(\d+) raw=([-.\d]+) turn=([-.\d]+) pitch=([-.\d]+)',s)
assert [int(i[0]) for i in samples]==[94,128,155],samples
for (_,raw,yaw,pitch),target in zip(samples,[(1.21,0),(0,.44),(-1.21,0)]):
    assert math.isclose(float(yaw),1.5*float(raw),abs_tol=.00001)
    assert abs(float(yaw)-target[0])<.0001 and abs(float(pitch)-target[1])<.0001
print("UE camera delta after directional selection, both signs and pitch OK")
