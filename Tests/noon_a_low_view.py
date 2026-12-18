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
