from pathlib import Path
import re,sys
src = Path(__file__).resolve().parents[1]/'Source/BBAEBIUS'
s=(src/'ArenaMode.cpp').read_text('utf-8')
assert s.index('Skid.append(Runtime->Characters);')<s.index('Runtime->Upload(Geometry,0,Runtime->Characters)')
if len(sys.argv)>1:
    log=Path(sys.argv[1]).read_text('utf-8-sig',errors='replace')
    found=[tuple(map(int,x)) for x in re.findall(r'ARENA_SKID c=(\d+) f=(\d+) live=(\d+) sand=(\d+) mud=(\d+)',log)]
    rows={c:(n,s,m) for c,f,n,s,m in found if f==145}
    assert len(rows)==5 and all(n==0 for n,s,m in rows.values()),rows
    assert rows[1][1]>0 and rows[1][2]==0 and rows[2][2]>0,rows
    assert all(rows[c]==(0,0,0) for c in (0,3,4))
    assert max(r[2] for r in found)<=192
    print('dry/wet at end',rows[1],rows[2])
print('slide pass inserted before arena upload')
