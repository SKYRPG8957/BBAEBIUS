from pathlib import Path
import re,sys
code=(Path(__file__).resolve().parents[1]/'Source/BBAEBIUS/FieldCamera.inl').read_text('utf-8-sig')
correction=code[code.index('void Correction('):code.index('void Controls(')]
assert correction.index('if(First||')<correction.index('LowView.step(')
assert 'Sight.reset();Motion.reset();LowView.reset();' in correction
assert correction.index('Offset+=Right*Shift.across')<correction.index('Room(Eye,Towards,Offset.Size())')<correction.index('Eye+=Towards*AllowedDistance')
assert 'MakeRoom(FVector::ZeroVector,false)' in correction
assert 'MakeRoom(Offset,InFront&&!A.mounted&&!A.prone()' in correction
assert 'G.elevation=' not in correction and 'G.yaw=' not in correction
assert 'LowDrop/13.' in correction and '(.87+.32*LowBlend)*(ToPivot|Right)' in correction
from math import atan2, tan, radians
# Rectilinear reference. At 1 m in front of the hero in a 16:9 frame the
# target axis stays close to centre without using any opponent coordinates.
for sign in (-1,1):
    for boom in (248,385,515):
        side=sign*195
        depth=boom+min(.70*boom,230)
        axis=atan2(side,boom+100)
        def centre(weight):
            return 800+800*tan(atan2(weight*side,depth)-axis)/tan(radians(40))
        assert abs(centre(1.19)-800)<35 and abs(centre(1.19)-800)<abs(centre(.87)-800)
def strikes(p):
    lines=Path(p).read_text('utf-8-sig',errors='ignore')
    assert 'ARENA_STEP_END actions=31' in lines
    return re.findall(r'ARENA_STEP_HIT c=[^\r\n]+',lines)
if len(sys.argv)>1:
    assert len(sys.argv)==3
    before,after=map(strikes,sys.argv[1:])
    assert len(before)==4 and before==after
    print(*after,sep='\n')
print('low view collision, first person, free look and ownership checks passed')
