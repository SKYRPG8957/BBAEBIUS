"""Keep both local bases independent; optionally check a clean 60 Hz UE impact run."""
from argparse import ArgumentParser
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1] / 'Source' / 'BBAEBIUS'
code = (root/'Performer.inl').read_text('utf-8-sig')
cut = code.split('struct FSource {', 1)[1].split('FVector ImpactLocation(', 1)[0]
assert "TWeakObjectPtr<USceneComponent> Loose" in cut and "Edge.Loose.Get()" in cut
for frame, out, across, point, axis in (
    ('Body','Normal','Along','Offset','Away'),
    ('PieceFrame','PartNormal','PartAlong','Part','-Away')):
    assert f"{point}={frame}.InverseTransformPosition(Joint)" in cut
    assert f"{out}={frame}.InverseTransformVectorNoScale({axis})" in cut
    assert f"{across}={frame}.InverseTransformVectorNoScale(Across)" in cut
    target = 'Base' if frame == 'Body' else frame
    assert f"{target}.TransformPosition(Edge.{point})" in cut
    for dim in (out, across):
        assert f"{target}.TransformVectorNoScale(Edge.{dim})" in cut
mapping = re.sub(r"\s+", "", cut.split("void VisitCuts(", 1)[1])
assert ("constintZone=I==Sand::ImpactSite::RightLeg?int(Sand::Leg):"
        "I==Sand::ImpactSite::RightArm?int(Sand::Arm):I;") in mapping
assert "Write(AtBody,AxisBody,AcrossBody,Zone," in mapping
assert "Write(At,Out,Axis,Zone," in mapping
assert code.index('*this=FPerformer()') < code.index('if(Fallen)return;')
print('Body and detached cut frames use independent parents and opposing normals')
parser = ArgumentParser()
parser.add_argument('--log',type=Path)
args = parser.parse_args()
if args.log:
    data = args.log.read_text('utf-8',errors='replace')
    rows = [tuple(map(int,m)) for m in re.findall(
        r'ARENA_WOUND frame=(\d+) parent=(\d+) part=(\d+) jets=(\d+) floor=(\d+)',data)]
    assert rows and rows[0][:3]==(127,1,1) and rows[-1][0]>=180, rows
    assert all(p==q==1 and n<199 and landed<=jets for n,p,q,jets,landed in rows)
    assert all(a[0]<b[0] and a[3]<=b[3] and a[4]<=b[4] for a,b in zip(rows, rows[1:]))
    assert rows[-1][3]>rows[0][3] and rows[-1][4]>rows[0][4]
    assert 'ARENA_IMPACT_END gameplay_failures=0' in data
    print('Live UE attachment, sustained emission and sand impact at',len(rows),'samples')
