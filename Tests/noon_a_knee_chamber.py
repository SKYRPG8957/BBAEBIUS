from pathlib import Path
import re,sys,math
root=Path(__file__).resolve().parents[1]/'Source/BBAEBIUS'
src=(root/'ArenaMode.cpp').read_text('utf-8-sig')
assert 'FitHeldBlade(Game.a,Motion' in src and 'Pivot,Other,Hero.Skin);' in src
for arg in sys.argv[1:]:
    log=Path(arg).read_text('utf-8-sig',errors='replace')
    axes={}
    for c,f,axis in re.findall(r'ARENA_KNEE c=(\d+) f=(\d+) right=1 .*? axis=([0-9.,-]+)',log):
        axes[int(c),int(f)]=list(map(float,axis.split(',')))
    assert len(axes)==165
    for c in range(3):
        turns=[]
        for n in range(56,110):
            a,b=axes[c,n-1],axes[c,n]
            assert abs(math.hypot(*b)-1)<.0001
            turns.append((math.degrees(math.acos(min(1,max(-1,sum(x*y for x,y in zip(a,b)))))),n))
        angle,n=max(turns)
        print('case',c,'max turn deg',round(angle,2),'frame',n)
        assert angle<50
print('low stance chamber checks passed')
