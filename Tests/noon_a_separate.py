"""Check the live UE socket branch before the joint is hidden."""
from pathlib import Path
import re

root=Path(__file__).resolve().parents[1]/'Source'/'BBAEBIUS'
armory=(root/'Armory.inl').read_text('utf-8-sig').split('void FPerformer::Separate(',1)[1]
performer=(root/'Performer.inl').read_text('utf-8-sig')
assert performer.index('Separate(Bone,F.push)') < performer.index('Skin->HideBoneByName(Bone,PBO_None)')
expected={4:'head',9:'thigh_r',11:'foot_r',13:'upperarm_l',16:'thigh_l',18:'foot_l'}
assert set(map(int,re.findall(r'Index!=(\d+)',armory.split('return;',1)[0])))==set(expected)
for name in expected.values():
    assert '"'+name+'"' in performer
assert 'Index==11||Index==18' in armory and 'Index==9||Index==11' in armory
assert 'if(!Crown&&!IsAnkle)' in armory
for child in ('calf_r','calf_l','lowerarm_l'):
    assert child in armory
calls=['Skin->GetParentBone(Bone)','Shape->SetWorldTransform(Frame)',
       'Source.Bind(SocketParent,Frame,Shape,Pivot.GetLocation(),Axis,IsAnkle)',
       'Shape->RegisterComponent()', 'Piece->SetupAttachment(Shape)', 'Shape->SetSimulatePhysics(true)']
assert 'Axis=LeftArm?Segment.GetSafeNormal()*.61+Axis.GetSafeNormal()*.52:Segment;' in armory
assert armory.index(calls[2]) < armory.index('if(LeftArm)Source.Offset=SocketParent.InverseTransformPosition(') < armory.index(calls[3])
steps=[armory.index(pattern) for pattern in calls]
assert steps==sorted(steps)
print('Six cut joints, proximal axis and pre-physics socket binding verified')
