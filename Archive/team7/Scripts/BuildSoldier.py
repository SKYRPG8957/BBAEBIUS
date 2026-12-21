"""Generate a separate reduced background cast mesh. Leave the close-up actor alone."""
import unreal
src='/Game/Headland/Cast/Littoral41/SK_Minwoo'
dst='/Game/BBAEBIUS/Generated/SK_Levy'
assets=unreal.EditorAssetLibrary
sys=unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
mesh=assets.load_asset(dst) if assets.does_asset_exist(dst) else assets.duplicate_asset(src,dst)
n=sys.get_num_verts(mesh,0)
unreal.log('LEVY vertices before '+str(n))
if n>65000 and sys.get_lod_count(mesh)<5:
    props=dict(sys.get_lod_properties(mesh,0))
    edit={k:"0.045" for k in props if k.split(".")[-1] in ["NumOfTrianglesPercentage","NumOfVertPercentage"]}
    if edit:
        sys.set_lod_properties(mesh,0,edit)
        assert unreal.SkeletalMeshEditorSubsystem.regenerate_lod(mesh,1,True,True)
    else:
        assert unreal.SkeletalMeshEditorSubsystem.regenerate_lod(mesh,5,False,False)
    assert assets.save_loaded_asset(mesh,False)
unreal.log('LEVY result '+str([sys.get_num_verts(mesh,i) for i in range(sys.get_lod_count(mesh))]))
