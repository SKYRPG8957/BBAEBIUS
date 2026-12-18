from pathlib import Path
p=Path(__file__).resolve().parents[1]/'Source/BBAEBIUS'
src=(p/'GroundPose.inl').read_text('utf-8-sig')
part=src[src.index('void ReadLowCut'):src.index('void ClearWrist')]
assert 'for(const USceneComponent* Item:Skin->GetAttachChildren())' in part
assert 'Item->GetAttachParent()!=Skin' in part and '!Item->IsVisible()' in part
assert 'Item->GetAttachSocketName()!=TEXT("hand_r")' in part
assert '!Item->ComponentHasTag(TEXT("ArenaWeaponGrip"))' in part
assert any('ArenaWeaponGrip' in (p/f).read_text('utf-8-sig') for f in ('Armory.inl','Performer.inl'))
print('visible attached right grip only')
