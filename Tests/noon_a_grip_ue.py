from pathlib import Path

source=(Path(__file__).resolve().parents[1]/'Source/BBAEBIUS/CastMotion.cpp').read_text('utf-8-sig')
assert 'const auto* Skin=State->GetSkelMeshComponent();' not in source
start=source.index('auto* Skin=State->GetSkelMeshComponent();')
stop=source.index('virtual void PostEvaluate(',start)
grips=source[start:stop]
assert grips.count('Skin->IsBoneHiddenByName(')==3
assert 'ArenaShieldGrip' in grips and 'ArenaWeaponGrip' in grips
assert grips.index('Skin->IsBoneHiddenByName(Socket)')<grips.index('Sand::GripAim::read(')
print('UE 5.9 grip checks exclude hidden hand, forearm and upper arm before evaluation')
