"""Each forward running pose must be read once. Compare full chains, not planted toes."""
from pathlib import Path
import re,sys
src=(Path(__file__).resolve().parents[1]/'Source/BBAEBIUS/ArenaMode.cpp').read_text('utf-8-sig')
assert 'RemoveTickPrerequisiteComponent(Old)' in src and 'AddTickPrerequisiteComponent(Mesh)' in src
assert 'WaitForPose(0,Hero.Skin);WaitForPose(1,Rival.Skin);' in src
assert src.index('Rival.Update(GetWorld(),ShownRival')<src.index('WaitForPose(0,Hero.Skin)')<src.index('Hero.Weapons(Game.a')
def evaluate(path):
    log=Path(path).read_text('utf-8-sig',errors='replace')
    rows={}
    for c,f,leg in re.findall(r'ARENA_STEP c=([12]) f=(\d+) [^\r\n]*? legs=([0-9.,-]+)',log):
        rows[int(c),int(f)]=tuple(map(float,leg.split(',')))
    assert len(rows)==292
    for c in [1,2]:
        same=[f for f in range(40,79) if rows[c,f]==rows[c,f-1]]
        print(path,c,'repeated complete poses',same)
        assert not same
for path in sys.argv[1:]:evaluate(path)
print('combat pose ordering OK')
