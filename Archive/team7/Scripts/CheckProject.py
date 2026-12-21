import unreal
assets = unreal.EditorAssetLibrary
assert unreal.load_class(None, '/Script/BBAEBIUS.ArenaMode')
assert unreal.load_class(None, '/Script/BBAEBIUS.ArenaHUD')
assert unreal.load_class(None, '/Script/BBAEBIUS.CastMotion')
for m in ('M_ArenaVertex','M_Cinders','M_Patina','M_Course','M_WetCoat','M_WetHair','M_Gallery','M_Cast','M_SkinShade','M_ClothShade','SK_Levy','Faces'):
    assert assets.load_asset('/Game/BBAEBIUS/Generated/'+m)
cast = '/Game/Headland/Cast/'
assert assets.load_asset(cast+'G_Portrait29')
model=assets.load_asset(cast+'Littoral41/SK_Minwoo')
assert model
skel=model.get_editor_property('skeleton')
assert skel
for folder, names in [('Portrait24','idle walk jog run'),('Littoral41','attack attack2 attack3 hurt guard roll dash')]:
    for name in names.split():
        seq=assets.load_asset(cast+folder+'/A_Minwoo_'+name)
        assert seq and seq.get_editor_property('skeleton')==skel, name
        assert seq.get_editor_property('sequence_length') > 0, name
horse='/Game/BBAEBIUS/Generated/Warhorse/Warhorse/SkeletalMeshes/Warhorse'
mount=assets.load_asset(horse)
assert mount
for action in ['Idle','Walk','Trot','Gallop','Graze','Rear']:
    seq=assets.load_asset(horse+action)
    assert seq and seq.get_editor_property('skeleton')==mount.get_editor_property('skeleton')
    assert seq.get_editor_property('sequence_length')>0
from pathlib import Path
import struct
root=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))/'Content/Field'
assert (root/'Coat.bin').stat().st_size==15430*28
with (root/'Heads.bin').open('rb') as data:
    for i in range(6):
        points,faces=struct.unpack('<ii',data.read(8))
        assert 478<points<4096 and 1<faces<8192
        assert len(data.read(points*20+faces*12))==points*20+faces*12
    assert not data.read(1)
unreal.log('ARENA_FIELD_11_PLUS_6_OK')
