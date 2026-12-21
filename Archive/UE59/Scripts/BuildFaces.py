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

# Head-local coordinates in units of 8.70 cm, shared by both corneal domes.
# Keep a low, broad specular lobe for the tear film. A planar metallic
# reflection of the entire cavea obscures the pupil in a close shot.
mat=master('M_Orbit')
if not mat:
    mat=assets.load_asset(folder+'/M_Orbit')
    lib.delete_all_material_expressions(mat)
uv=expression(mat,unreal.MaterialExpressionTextureCoordinate,-1120,-200)
gaze=expression(mat,unreal.MaterialExpressionVectorParameter,-1150,160,
                parameter_name='EyeLine',default_value=unreal.LinearColor(0,-.009,0,0))
occlusion=expression(mat,unreal.MaterialExpressionVertexColor,-1180,510)
nodes={'Coord':(uv,''),'Look':(gaze,''),'Shade':(occlusion,'R')}
iris="""
float2 d=(Coord-Look.xy)*11.87;
float r=length(d);
float a=atan2(d.y,d.x);
float stripe=.44*sin(a*37.+3.*r)+.27*sin(67.*a+2.*sin(5.*a+r))+.29*cos(22.*a-r*5.);
float rim=1.-smoothstep(.81,.98,r);
float sun=saturate(.58+d.y*.32);
float3 fibre=float3(.142,.060,.023)*(.63+.20*stripe+.21*sin(r*17.+stripe*1.3))*sun;
float3 umber=lerp(float3(.010,.006,.005),fibre,rim);
umber=lerp(float3(.002,.001,.001),umber,smoothstep(.435,.495,r));
float3 white=lerp(float3(.251,.208,.176),float3(.124,.052,.035),smoothstep(.105,.199,abs(Coord.x)));
float shade=.59+.41*smoothstep(-.054,.064,Coord.y);
float3 globe=lerp(umber,white,smoothstep(.973,1.038,r))*shade;
return globe*Shade;
"""
ot=unreal.CustomMaterialOutputType
calc(mat,iris,nodes,ot.CMOT_FLOAT3,mp.MP_BASE_COLOR,0)
calc(mat,"""
float2 h=(Coord-Look.xy*.73)+float2(.026,.020);
float catchlight=1.-smoothstep(.001,.008,length(h));
float edge=(1.-smoothstep(.002,.004,length(h-float2(.011,-.001))))*.46;
return (catchlight+edge)*float3(.58,.51,.46)*Shade;
""",nodes,ot.CMOT_FLOAT3,mp.MP_EMISSIVE_COLOR,330)
for slot,amount,y in ((mp.MP_ROUGHNESS,.33,600),(mp.MP_SPECULAR,.22,735)):
    k=expression(mat,unreal.MaterialExpressionConstant,-430,y,r=amount)
    assert lib.connect_material_property(k,'',slot)
assets.save_loaded_asset(mat)
unreal.log('ORBIT MATERIAL READY')
