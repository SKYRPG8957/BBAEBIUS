"""Check UE button routing and, when supplied, a native -ArenaFootActionCheck log."""
from pathlib import Path
from math import isfinite
import re,sys

s=(Path(__file__).resolve().parents[1]/'Source/BBAEBIUS/ArenaMode.cpp').read_text('utf-8-sig')
for key,button in [('C','Sand::Crouch'),('SpaceBar','Sand::Jump'),('F','Guard'),('LeftControl','Creep')]:
    assert s.count('Read(EKeys::'+key+','+button+');')==1
assert 'Read(EKeys::SpaceBar,Guard)' not in s
fixture=s.split('void StepKeys(',1)[1].split('void StepObserve(',1)[0]
assert not any(word in fixture for word in ('.receive(','.note(','.target=','.posture=', '.measuredHit(', '.cut='))
assert 'if(FootActionCheck){StepKeys(Pulse);return;}' in s
if len(sys.argv)<2:
    print('PASS input wiring. Native replay log not supplied.')
    raise SystemExit(0)
log=Path(sys.argv[1]).read_text(encoding='utf-8-sig',errors='replace')
def events(name):
    for cells in re.findall(r'\bARENA_STEP'+name+r' ([^\r\n]+)',log):
        data=dict(cell.split('=',1) for cell in cells.split() if '=' in cell)
        yield {k:(tuple(map(float,v.split(','))) if ',' in v else float(v)) for k,v in data.items()}
rows=list(events(''))
hits=list(events('_HIT'))
assert len(rows)==5*146
assert list(events('_END'))[0]['actions']==31
slides=[]
for c in range(5):
    seq=[r for r in rows if r['c']==c]
    assert [x['f'] for x in seq]==list(range(146))
    assert all(isfinite(x) for r in seq for val in r.values() for x in (val if isinstance(val,tuple) else (val,)))
    active=[r for r in seq if r['swing']>0]
    assert active
    print(c,'first/last swing',active[0]['f'],active[-1]['f'],'cut',active[0]['cut'],'pelvis',min(r['pelvis'] for r in seq),'toes',min(min(r['toes']) for r in seq))
    if c==0:
        assert any(r['block'] and r['duck']>.95 for r in seq)
        assert min(r['pelvis'] for r in seq)<seq[8]['pelvis']-20
    if c in (1,2):
        part=[r for r in seq if r['slide']]
        assert part and max(r['low'] for r in part)>.95 and seq[-1]['scrape']==(c==1)
        slides.append(part[-1]['x']-seq[int(part[0]['f'])-1]['x'])
        assert max(abs(r['legs'][0]-r['legs'][2]) for r in part)>50
    if c<3:
        assert active[0]['cut']==4
    if c==3:
        assert active[0]['cut']==1 and max(r['lift'] for r in seq)>.6 and seq[-1]['air']==0
        assert all(max(r['loads'])<.01 for r in seq if r['lift']>.15)
assert slides[1]>slides[0]*1.2
print('slide distances',slides,'measured contacts',[(r['c'],r['zone'],r['height']) for r in hits])
assert all(any(r['c']==i and r['measured'] and not r['shield'] and r['zone']==(3 if i==3 else 2) for r in hits) for i in range(4))
print('PASS low guard, contact regions, slide support, dry abrasion and landing')
