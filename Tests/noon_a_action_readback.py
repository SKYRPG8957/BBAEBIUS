"""Follow each measured low hit into the actual active blood pool and injury reaction."""
from pathlib import Path
import re,sys
root=Path(__file__).resolve().parents[1]
src=(root/'Source/BBAEBIUS/ArenaMode.cpp').read_text('utf-8-sig')
assert 'ARENA_STEP_RESPONSE ' in src and 'Flow.arcs' in src
assert 'Drop.owner!=Duel.b.slot+1||' in src
pool=(root/'Source/BBAEBIUS/ImpactFlow.h').read_text('utf-8-sig')
assert 'g.bySlot(id-1)' in pool
for arg in sys.argv[1:]:
    raw=Path(arg).read_text('utf-8-sig',errors='replace')
    hits=[int(x) for x in re.findall(r'ARENA_STEP_HIT c=(\d+)',raw)]
    cases={}
    for text in re.findall(r'ARENA_STEP_RESPONSE ([^\r\n]+)',raw):
        r={k:float(v) for k,v in re.findall(r'([a-z_]+)=([.0-9-]+)',text)}
        cases.setdefault(int(r['c']),[]).append(r)
    assert set(hits)==set(cases)
    for i,rs in cases.items():
        start=rs[0]
        peak=lambda k:max(x[k] for x in rs)
        print('case',i,'slot, side, weapon, load, wound',*[start[k] for k in ('slot','right','action','load','depth')], 'max flash, drops, reach, floor',*[peak(k) for k in ('flash','drops','reach_cm','landed')])
        assert len(rs)>10 and not start['guarded']
        if start['depth']>0 and start['action'] in (0,1):
            assert peak('events')>=1 and peak('drops')>=1 and peak('landed')>=1
        if i<3: assert start['zone']==2
print('attack consequences OK')
