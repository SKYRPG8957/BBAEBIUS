from pathlib import Path
import re,sys
from math import isfinite,dist
s=(Path(__file__).resolve().parents[1]/'Source/BBAEBIUS/ArenaMode.cpp').read_text('utf-8-sig')
assert 'ARENA_KNEE ' in s and 'auto Dist=Sand::closest(Edge,Shin);' in s
assert 'upperarm_r' in s and 'lowerarm_r' in s and 'wrist=%.5f' in s
if len(sys.argv)>1:
    log=Path(sys.argv[1]).read_text('utf-8-sig',errors='replace')
    pairs={}
    for text in re.findall(r'ARENA_KNEE ([^\r\n]+)',log):
        v=dict(cell.split('=',1) for cell in text.split() if '=' in cell)
        assert all(isfinite(float(x)) for cell in v.values() for x in cell.split(','))
        for name in ['u','v']:
            assert 0<=float(v[name])<=1
        pairs[int(v['c']),int(v['f']),int(v['right'])]=v
        upper,elbow,wrist,grip=[list(map(float,v[key].split(','))) for key in ('upper','elbow','wrist','grip')]
        assert .14<dist(upper,elbow)<.55 and .12<dist(elbow,wrist)<.50
        assert dist(grip,wrist)<.17
    assert len(pairs)==330
    for c in range(3):
        for leg in range(2):
            group=[pairs[c,t,leg] for t in range(55,110)]
            print(c,leg,'grip/handle nearest cm',*(min(float(v[n]) for v in group) for n in ('hand_cm','handle_cm')))
print('knee capture OK')
