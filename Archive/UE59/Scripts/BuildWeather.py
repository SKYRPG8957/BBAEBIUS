import unreal
from pathlib import Path
exec((Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))/'Content/Python/init_unreal.py').read_text(encoding='utf-8-sig'))
horse='/Game/BBAEBIUS/Generated/Warhorse/Warhorse/Textures/'
def weather(key,path,normal,rough,skinned):
    mat=master('M_Wet'+key)
    if mat is None:return
    if skinned:
        mat.set_editor_property('used_with_skeletal_mesh',True)
        mat.set_editor_property('used_with_morph_targets',True)
    def sample(leaf,kind,y):
        tex=assets.load_asset(leaf)
        assert tex,leaf
        return expression(mat,unreal.MaterialExpressionTextureSample,-950,y,texture=tex,sampler_type=kind)
    tint=sample(path,unreal.MaterialSamplerType.SAMPLERTYPE_COLOR,0)
    bumps=sample(normal,unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL,360)
    wet=expression(mat,unreal.MaterialExpressionScalarParameter,-1150,-300,parameter_name='Wetness',default_value=0.)
    uv=expression(mat,unreal.MaterialExpressionTextureCoordinate,-1100,680)
    calc(mat,'return Diffuse*lerp(1.0,.39,Wet);',{'Diffuse':(tint,'RGB'),'Wet':(wet,'')},unreal.CustomMaterialOutputType.CMOT_FLOAT3,mp.MP_BASE_COLOR,0)
    calc(mat,'float a=saturate(.6+.4*N.x+.25*sin(UV.x*813.+N.y*4)); return lerp('+str(rough)+',.09+.21*a,Wet);',
         {'Wet':(wet,''),'N':(bumps,'RGB'),'UV':(uv,'')},unreal.CustomMaterialOutputType.CMOT_FLOAT1,mp.MP_ROUGHNESS,320)
    calc(mat,'float2 k=UV*float2(240.,86.); float drop=saturate(1.-length(frac(k)-.5)*9.);return normalize(float3(N.xy*(1.-.25*Wet)+Wet*drop*(frac(k)-.5)*3.,N.z));',
        {'N':(bumps,'RGB'),'Wet':(wet,''),'UV':(uv,'')},unreal.CustomMaterialOutputType.CMOT_FLOAT3,mp.MP_NORMAL,640)
    assets.save_loaded_asset(mat)
weather('Coat',horse+'fur',horse+'fur_normal',.59,True)
weather('Hair',horse+'hair',horse+'hair_normal',.56,True)
weather('Ground','/Game/Headland/Sources/T_mud_forest_D_5e5e95','/Game/Headland/Sources/T_mud_forest_N_8ebe81',.81,False)
