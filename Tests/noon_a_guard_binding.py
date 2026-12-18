"""Both the stereo mixer and renderer must take the one measured panel."""
from pathlib import Path
import sys, re
src=Path(__file__).resolve().parents[1]/'Source/BBAEBIUS'
s=(src/'ArenaMode.cpp').read_text(encoding='utf-8')
assert 'FGuardSurface::Resolve(Impacts.panels,Duel,Victim,TargetCast,GearHit.touch.point)' in s
assert 'Rival.Pose,Runtime->Impacts.panels);' in s
assert 'Runtime->FX.Frame(Geometry,Game,Eye,Aim,Runtime->Clock,Runtime->Impacts.panels);' in s
assert 'D.type==2' not in (src/'Afterglow.inl').read_text(encoding='utf-8')
if len(sys.argv)>1:
    log=Path(sys.argv[1]).read_text(encoding='utf-8-sig',errors='replace')
    rows=re.findall(r'ARENA_GUARD_SURFACE serial=\d+ fitted=(\d) material=(\d+)',log)
    counts=[int(x) for x in re.findall(r'ARENA_GUARD_FLECKS count=(\d+)',log)]
    assert rows and all(x==('1','3') or x==('1','2') for x in rows),rows
    assert 0<len(counts)<=rows.count(('1','3')),counts
    assert min(counts)>0 and max(counts)<=10
    print(len(rows),'guards, metal',rows.count(('1','3')),'wood',rows.count(('1','2')),'bursts',counts)
print('shared panel binding OK')
