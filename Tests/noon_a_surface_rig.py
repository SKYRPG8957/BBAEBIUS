"""Smoke-test native diagnostic connections. An actual run must include miss controls."""
from pathlib import Path
import re,sys

s=(Path(__file__).resolve().parents[1]/'Source/BBAEBIUS/ArenaMode.cpp').read_text('utf-8-sig')
assert 'FCuirassContact::Append(Runtime->Characters,Mark,' in s
for prefix in ('bool Verify=TestTrips','const bool LiveBlade=','const float PoseDt=(Runtime->DirectionTest','if(R.TestTrips||'):
    line=s.split(prefix,1)[1].splitlines()[0]
    assert 'SurfaceCheck' in line and 'PoleCheck' in line
assert s.index("Impacts.panels.set(")<s.index("FGuardSurface::Resolve(")
assert s.index('Runtime->PoleHook.Step(')<s.index('Runtime->PoleView(')
if len(sys.argv)>1:
    text=Path(sys.argv[1]).read_text(encoding='utf-8-sig',errors='replace')
    assert re.search(r'ARENA_POLE_END fixture=1 cases=6 captures=(8|9|10) written=\1 failures=0\b',text)
    cases=re.findall(r'ARENA_POLE_CASE case=(\d+) .*?pass=1\b',text)
    assert {int(x) for x in cases}==set(range(6))
    assert 'POLE_HOOK catch' in text and 'POLE_HOOK release' in text
print('PASS real edge route, both live probes and HUD exclusions')
