"""Compare the emitted mark with the full resolution weapon segment."""
from pathlib import Path
import re,sys
s=(Path(__file__).resolve().parents[1]/'Source/BBAEBIUS/ArenaMode.cpp').read_text('utf-8-sig')
assert 'Cuirass.Strike(Game,Actor,After,Mark,(&After==&Game.a)?&Rival:&Hero)' in s
if len(sys.argv)>1:
    logs=Path(sys.argv[1]).read_text('utf-8-sig',errors='replace')
    row=re.findall(r'ARENA_SURFACE_ALIGNMENT case=1 .*?blade_gap_mm=([-.\d]+) .*?radius_mm=([.\d]+)',logs)
    assert 'ARENA_SURFACE_END passed=2 resets=2 ' in logs and row
    offsets=[abs(float(gap)+float(rad)) for gap,rad in row]
    print('centreline distance (mm)',offsets)
    assert min(offsets)<2.0
print('visible opponent grip supplied for both actors')
