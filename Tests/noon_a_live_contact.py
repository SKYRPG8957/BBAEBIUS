from pathlib import Path
import re,sys
s=(Path(__file__).resolve().parents[1]/'Source/BBAEBIUS/ArenaMode.cpp').read_text('utf-8-sig')
stages=['Runtime->Trace.reset(','Runtime->Cuirass.Reset();','Runtime->Blade.sample(','Runtime->Cadence.step(','Runtime->EdgeA.Check(','Runtime->EdgeB.Check(','Runtime->Cadence.apply<','Runtime->Trace.record(','Runtime->Cuirass.Strike(','RecordContact(Hero,','RecordContact(Rival,','Runtime->Trace.visible(','Runtime->Cuirass.View(','Runtime->SurfaceView(']
assert [s.index(x) for x in stages]==sorted(s.index(x) for x in stages)
for x in stages[5:9]:
    assert s.count(x)==1,x
assert 'FractureCheck||SurfaceCheck' in s and 'Runtime->FractureCheck||Runtime->SurfaceCheck' in s
if len(sys.argv)>1:
    t=Path(sys.argv[1]).read_text(encoding='utf-8-sig',errors='replace')
    assert 'ARENA_SURFACE_HIT' in t
    assert re.search(r'ARENA_SURFACE_END .*?failures=0\b',t)
print("PASS connected after both edge sweeps with one mark per accepted contact")
