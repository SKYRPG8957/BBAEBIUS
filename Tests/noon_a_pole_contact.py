from pathlib import Path
import re,sys

root=Path(__file__).resolve().parents[1]/'Source/BBAEBIUS'
s=(root/'ArenaMode.cpp').read_text(encoding='utf-8-sig')
assert s.index('Trips.Clear()')<s.index('Lane.Cut()')<s.index('Trips.Step(')
order=['Trips.Step(', 'PoleHook.Held(Shape)', 'Runtime->Blade.sample(', 'Runtime->Cadence.apply<', 'Runtime->PoleHook.Step(']
assert [s.index(k) for k in order]==sorted(s.index(k) for k in order)
assert s.count('PoleHook.Step(')==1
view=(root/'FootTripView.inl').read_text(encoding='utf-8-sig')
assert 'if(Held(Shape))continue;' in view
if len(sys.argv)>1:
    log=Path(sys.argv[1]).read_text(encoding='utf-8-sig',errors='replace')
    events=re.findall(r'POLE_HOOK (catch|release) part=(\d+)',log)
    pending=set()
    for verb,part in events:
        if verb=='catch':
            assert part not in pending
            pending.add(part)
        else:
            pending.remove(part)
    assert events and not pending
print('PASS pole contact, prior-step exclusion, pause release')
