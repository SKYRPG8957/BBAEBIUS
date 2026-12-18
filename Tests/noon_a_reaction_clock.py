from pathlib import Path
import sys,re
s=(Path(__file__).resolve().parents[1]/'Source/BBAEBIUS/ArenaMode.cpp').read_text('utf-8-sig')
assert 'FootActionCheck&&!StepFilm&&FParse::Param(FCommandLine::Get(),TEXT("ArenaStep120"))' in s
assert 'if(!StepSub)TestController(PC);' in s
assert 'FReactionProbe::Observe(Rival,Duel.b,Test,N,FrameStep,StepSub)' in s
assert 'Runtime->Step120?1.f/120:1.f/60' in s
for slices in [1,2]:
    sub=keys=0
    for i in range(753*slices):
        sub=int(slices==2 and keys and sub==0)
        if not sub: keys+=1
        assert keys==1+i//slices and sub==i%slices
        assert abs((keys-1)/60+sub/120-i/(60*slices))<1e-10
for f in sys.argv[1:]:
    text=Path(f).read_text('utf-8-sig',errors='ignore')
    sub=2 if ' -ArenaStep120' in text else 1
    expected=[(c,n,k) for c in range(5) for n in range(50,146) for k in range(sub)]
    for kind in ('SIGNAL','CUE','POSE','STANCE'):
        samples=re.findall(r'ARENA_LEG_'+kind+r' c=(\d+) f=(\d+) sub=(\d+)',text)
        assert [tuple(map(int,x)) for x in samples]==expected,(kind,len(samples),sub)
    ticks=re.findall(r'ARENA_LEG_SIGNAL .*? dt=([\d.]+)',text)
    assert len(ticks)==len(expected) and all(abs(float(t)*60*sub-1)<.0001 for t in ticks)
    assert 'ARENA_STEP_END actions=31' in text
    print(f,len(expected),'matched animation samples',60*sub,'Hz')
print('single input schedule, paired reaction samples')
