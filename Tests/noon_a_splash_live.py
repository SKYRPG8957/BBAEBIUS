from pathlib import Path
import re,sys
src=(Path(__file__).resolve().parents[1]/'Source/BBAEBIUS/ArenaMode.cpp').read_text('utf-8-sig')
assert src.count('Sand::SplashStrand::draw(Runtime->Characters,Runtime->Flow)')==1
assert src.index('Runtime->Flow.draw(Runtime->Characters)')<src.index('Sand::SplashStrand::draw')<src.index('Runtime->Upload(Geometry,0,Runtime->Characters)')
for file in sys.argv[1:]:
    data=Path(file).read_text('utf-8-sig',errors='ignore')
    hits={(int(c),int(f)) for c,f in re.findall(r'ARENA_STEP_HIT c=(\d+) f=(\d+)',data)}
    wounds={}
    for c,f,owner,serial in re.findall(r'ARENA_STEP_WOUND c=(\d+) f=(\d+) owner=(\d+) serial=(\d+)',data):
        c,f,owner,serial=map(int,(c,f,owner,serial))
        assert owner in (0,1) and serial>0
        assert not owner or (c,f) in hits,(c,f,owner)
        wounds.setdefault((c,owner),[]).append(f)
    spray={}
    rows=re.findall(r'ARENA_STEP_SPRAY c=(\d+) f=(\d+) count=(\d+) hero=(\d+) foe=(\d+)',data)
    assert len(rows)==data.count('ARENA_STEP_SPRAY '),'missing victim split'
    for vals in rows:
        c,f,total,hero,foe=map(int,vals)
        assert hero+foe==total and 0<total<=24
        for owner,v in enumerate((hero,foe)):
            if not v: continue
            prior=[at for at in wounds.get((c,owner),[]) if at<=f<=at+15]
            assert prior,(c,f,owner,v)
            key=(c,owner,max(prior))
            assert f not in spray.setdefault(key,{}),(key,f)
            spray[key][f]=v
    for c,f in hits:
        assert f in wounds.get((c,1),[]),(c,f)
    for (c,owner),frames in sorted(wounds.items()):
        for f in frames:
            marks=spray.get((c,owner,f),{})
            assert len(marks)>=3,(c,owner,f,marks)
            print('case',c,'victim',owner,'contact',f,'active frames',len(marks),'peak',max(marks.values()))
    assert 'ARENA_STEP_END actions=31' in data
    if ' -ArenaStepMiss' in data: assert not (wounds or hits or rows)
print('one upload, every trail is tied to its victim and time of contact')
