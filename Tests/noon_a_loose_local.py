from pathlib import Path
import re,sys
p=Path(__file__).resolve().parents[1]/'Source/BBAEBIUS'
src=(p/'ArenaMode.cpp').read_text('utf-8-sig')
actor=(p/'Performer.inl').read_text('utf-8-sig')
branch=src[src.index('auto AppendCut='):src.index('Runtime->Upload(Geometry,0,Runtime->Characters)')]
assert '++Loose;return;' in branch and branch.index('Piece->Paint(')<branch.index('WoundSurface::append(')
assert 'FSource* Piece=nullptr' in branch
assert 'SetupAttachment(Body)' in actor and 'NoCollision' in actor
assert 'WorldPoint(Sand::V P){return FVector(P.x,P.y,P.z)*100.;}' in src
for name in sys.argv[1:]:
    log=Path(name).read_text('utf-8-sig',errors='ignore')
    patches=re.findall(r'LOOSE_PATCH part=(\d+) zone=(\d+) ankle=(\d+) vertices=(\d+) attached=(\d+) collision=(\d+)',log)
    assert patches and len(patches)==log.count('LOOSE_PATCH part=')
    for part,zone,ankle,count,attached,collision in patches:
        assert int(count)>0 and attached=='1' and collision=='0',(part,zone,ankle)
    assert re.search(r'ARENA_(POLE|TRIP|IMPACT)_END [^\r\n]*failures=0',log)
    print(name,len(patches),'sections on Chaos pieces')
print('detached surfaces use their rigid local frame or a single fallback')
