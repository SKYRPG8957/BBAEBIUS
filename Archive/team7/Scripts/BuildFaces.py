import unreal
from pathlib import Path
project=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
exec((project/'Content/Python/init_unreal.py').read_text(encoding='utf-8-sig'))
if not assets.does_asset_exist(folder+'/Faces'):
    task=unreal.AssetImportTask()
    for k,v in dict(filename=str(project/'ArtSource/Faces.png'),destination_path=folder,automated=True,save=True).items():task.set_editor_property(k,v)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
mat=master('M_Cast')
if mat:
    tex=assets.load_asset(folder+'/Faces')
    assert tex
    sample=expression(mat,unreal.MaterialExpressionTextureSample,-600,-150,texture=tex)
    assert lib.connect_material_property(sample,'RGB',mp.MP_BASE_COLOR)
    rough=expression(mat,unreal.MaterialExpressionConstant,-500,120,r=.56)
    lib.connect_material_property(rough,'',mp.MP_ROUGHNESS)
    assets.save_loaded_asset(mat)
mat=master('M_Course')
if mat:
    def sample(name,kind,y):
        tex=assets.load_asset('/Game/Headland/Sources/T_'+name)
        assert tex
        return expression(mat,unreal.MaterialExpressionTextureSample,-980,y,texture=tex,sampler_type=kind)
    tint=sample('mud_forest_D_5e5e95',unreal.MaterialSamplerType.SAMPLERTYPE_COLOR,0)
    bumps=sample('mud_forest_N_8ebe81',unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL,360)
    wet=expression(mat,unreal.MaterialExpressionScalarParameter,-1150,-300,parameter_name='Wetness',default_value=0.)
    snow=expression(mat,unreal.MaterialExpressionScalarParameter,-1150,-550,parameter_name='Ice',default_value=0.)
    uv=expression(mat,unreal.MaterialExpressionTextureCoordinate,-1100,680)
    params={'Wet':(wet,''),'Ice':(snow,''),'UV':(uv,''),'Mud':(tint,'RGB'),'N':(bumps,'RGB')}
    patch='float ridge=sin(UV.x*2.4+sin(UV.y*3.8))+sin(UV.y*1.89+sin(UV.x*7.2));float frost=saturate(Ice*1.36+Ice*(ridge*.37+N.r*.73)-.06);float pond=smoothstep(.12,1.1,Wet-ridge*.31+N.x*.4)*Wet;'
    calc(mat,patch+'return lerp(Mud*(1.21-.79*Wet),float3(.7,.79,.86)*(.89+N.x*.14),frost);',params,unreal.CustomMaterialOutputType.CMOT_FLOAT3,mp.MP_BASE_COLOR,0)
    calc(mat,patch+'return lerp(lerp(.77,.098,pond),lerp(.25,.61,frost),Ice);',params,unreal.CustomMaterialOutputType.CMOT_FLOAT1,mp.MP_ROUGHNESS,320)
    calc(mat,patch+'return normalize(float3(N.xy*(1-.83*pond-.41*frost),N.z));',params,unreal.CustomMaterialOutputType.CMOT_FLOAT3,mp.MP_NORMAL,640)
    assets.save_loaded_asset(mat)
