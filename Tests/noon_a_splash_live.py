from pathlib import Path
import re,sys
src=(Path(__file__).resolve().parents[1]/'Source/BBAEBIUS/ArenaMode.cpp').read_text('utf-8-sig')
assert src.count('Sand::SplashStrand::draw(Runtime->Characters,Runtime->Flow)')==1
assert src.index('Runtime->Flow.draw(Runtime->Characters)')<src.index('Sand::SplashStrand::draw')<src.index('Runtime->Upload(Geometry,0,Runtime->Characters)')
for file in sys.argv[1:]:
    data=Path(file).read_text('utf-8-sig',errors='ignore')
    hits={int(c):int(f) for c,f in re.findall(r'ARENA_STEP_HIT c=(\d+) f=(\d+)',data)}
    spray={}
    for c,f,v in re.findall(r'ARENA_STEP_SPRAY c=(\d+) f=(\d+) count=(\d+)',data):
        c,f,v=map(int,(c,f,v))
        assert c in hits and hits[c]<=f<=hits[c]+15 and 0<v<=24,(c,f,v)
        spray.setdefault(c,[]).append(v)
    for c in hits:
        assert len(spray.get(c,[]))>=3,(c,hits[c],spray)
        print('case',c,'active frames',len(spray[c]),'peak',max(spray[c]))
    assert 'ARENA_STEP_END actions=31' in data
print('one upload, no phantom streaks on missed cuts')
