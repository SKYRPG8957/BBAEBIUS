"""Check the live UE socket branch before the joint is hidden."""
from pathlib import Path
import re

root=Path(__file__).resolve().parents[1]/'Source'/'BBAEBIUS'
armory=(root/'Armory.inl').read_text('utf-8-sig').split('void FPerformer::Separate(',1)[1]
performer=(root/'Performer.inl').read_text('utf-8-sig')
assert performer.index('Separate(Bone,F.push)') < performer.index('Skin->HideBoneByName(Bone,PBO_None)')
expected={4:'head',6:'upperarm_r',9:'thigh_r',11:'foot_r',13:'upperarm_l',16:'thigh_l',18:'foot_l'}
assert set(map(int,re.findall(r'Index!=(\d+)',armory.split('return;',1)[0])))==set(expected)
for name in expected.values():
    assert '"'+name+'"' in performer
assert 'Index==11||Index==18' in armory and 'Index==9||Index==11' in armory
assert 'if(!Crown&&!IsAnkle)' in armory
for child in ('calf_r','calf_l','lowerarm_l','lowerarm_r'):
    assert child in armory
calls=['Skin->GetParentBone(Bone)','Shape->SetWorldTransform(Frame)',
       'Source.Bind(SocketParent,Frame,Shape,Pivot.GetLocation(),Axis,IsAnkle)',
       'Shape->RegisterComponent()', 'Piece->SetupAttachment(Shape)', 'Shape->SetSimulatePhysics(true)']
assert 'Axis=IsArm?Segment.GetSafeNormal()*.61+Axis.GetSafeNormal()*.52:Segment;' in armory
assert armory.index(calls[2]) < armory.index('if(IsArm)Source.Offset=SocketParent.InverseTransformPosition(') < armory.index(calls[3])
steps=[armory.index(pattern) for pattern in calls]
assert steps==sorted(steps)
section=(root/'SectionView.inl').read_text('utf-8-sig')
assert performer.index('if(Divide(F,Id))') < performer.index('Separate(Bone,F.push)')
assert 'Plane::Waist' in section and 'Station(Cut,Id)' in section
assert section.index('Source.Bind(PoseAt,Frame,Shape,Start,Axis') < section.index('Shape->SetSimulatePhysics(true)')
assert 'CutLeftArm' in section and 'CutRightArm' in section and 'CutWaist' in section
print('Seven fallback joints and measured cuts bind both surfaces before physics')
