"""Author the forum scan materials, sand, linen and surface response in UE 5.9."""
import unreal
import json
from pathlib import Path
project=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
exec((project/'Content/Python/init_unreal.py').read_text(encoding='utf-8-sig'))
scans=folder+'/Surfaces'
tools=unreal.AssetToolsHelpers.get_asset_tools()
ct=unreal.CustomMaterialOutputType
st=unreal.MaterialSamplerType
tc=unreal.TextureCompressionSettings
for filename in json.loads((project/'Scripts/Surfaces.json').read_text()):
    path=project/'ArtSource/Surfaces'/filename
    asset=scans+'/'+path.stem
    if not assets.does_asset_exist(asset):
        task=unreal.AssetImportTask()
        for k,v in dict(filename=str(path),destination_path=scans,automated=True,save=True).items():
            task.set_editor_property(k,v)
        tools.import_asset_tasks([task])
    obj=assets.load_asset(asset)
    assert obj,asset
    if filename.endswith('_N.png'):
        obj.set_editor_property('compression_settings',tc.TC_NORMALMAP)
        obj.set_editor_property('srgb',False)
    elif filename.endswith('_ARM.jpg'):
        obj.set_editor_property('compression_settings',tc.TC_MASKS)
        obj.set_editor_property('srgb',False)
    else:
        obj.set_editor_property('compression_settings',tc.TC_DEFAULT)
        obj.set_editor_property('srgb',True)
    assets.save_loaded_asset(obj)


def parameter(mat,name,default,y):
    return expression(mat,unreal.MaterialExpressionScalarParameter,-1270,y,
                      parameter_name=name,default_value=default)


def scan(mat,stone):
    values={}
    for i,(variable,suffix,kind) in enumerate([('Rock','D',st.SAMPLERTYPE_COLOR),
                                               ('Detail','N',st.SAMPLERTYPE_NORMAL),
                                               ('Packed','ARM',st.SAMPLERTYPE_MASKS)]):
        tex=assets.load_asset(scans+'/T_'+stone+'_'+suffix)
        assert tex
        sample=expression(mat,unreal.MaterialExpressionTextureSample,-930,i*330,texture=tex,sampler_type=kind)
        values[variable]=(sample,'RGB')
    return values


for kind,color in [('Block','float3(1.07,1.01,.92)'),('Wall','float3(.88,.94,1.)'),
                   ('Marble','float3(1.17,1.13,1.04)'),('Linen','float3(1.,1.,1.)')]:
    mat=master('M_Forum'+kind)
    if not mat:
        continue
    vals=scan(mat,kind)
    pos=expression(mat,unreal.MaterialExpressionWorldPosition,-1250,1160)
    vals['Site']=(pos,'')
    header='''
        float2 p=Site.xy+Site.z*float2(.39,.64);
        float ochre=sin(dot(p,float2(.0121,.0069))+sin(.017*Site.z))*.4+
                    sin(dot(p,float2(.0047,-.0033)))*.43;
        float grime=.88+.11*ochre+.09*smoothstep(50.,1800.,Site.z);
    '''
    formula=header+'return Rock*'+color+'*grime*(.39+.61*Packed.r);'
    if kind=='Linen':
        vals['Tint']=(expression(mat,unreal.MaterialExpressionVertexColor,-1260,-110),'RGB')
        formula='return Tint*(.61+Rock*1.15)*(.65+.35*Packed.r);'
    calc(mat,formula,vals,ct.CMOT_FLOAT3,mp.MP_BASE_COLOR,0)
    calc(mat,'return max(.37,Packed.g);',{'Packed':vals['Packed']},ct.CMOT_FLOAT1,mp.MP_ROUGHNESS,340)
    assert lib.connect_material_property(*vals['Detail'],mp.MP_NORMAL)
    assert lib.connect_material_property(vals['Packed'][0],'R',mp.MP_AMBIENT_OCCLUSION)
    assets.save_loaded_asset(mat)


mat=master('M_ArenaSand')
if mat is None:
    mat=assets.load_asset(folder+'/M_ArenaSand')
    lib.delete_all_material_expressions(mat)
if mat:
    vals=scan(mat,'Sand')
    for n,suffix,kind in [('Clay','D_5e5e95',st.SAMPLERTYPE_COLOR),('Ruts','N_8ebe81',st.SAMPLERTYPE_NORMAL)]:
        tex=assets.load_asset('/Game/Headland/Sources/T_mud_forest_'+suffix)
        assert tex
        vals[n]=(expression(mat,unreal.MaterialExpressionTextureSample,-1250,1320 if n=='Ruts' else 970,
            texture=tex,sampler_type=kind),'RGB')
    vals['UV']=(expression(mat,unreal.MaterialExpressionTextureCoordinate,-1280,-210),'')
    vals['Site']=(expression(mat,unreal.MaterialExpressionWorldPosition,-920,-380),'')
    vals['Wet']=(parameter(mat,'Wetness',0.,-500),'')
    vals['Ice']=(parameter(mat,'Ice',0.,-650),'')
    vals['Seconds']=(parameter(mat,'Seconds',0.,-800),'')
    vals['Rain']=(parameter(mat,'Rain',0.,-950),'')
    soil=assets.load_asset(scans+'/T_Sand_ARM')
    assert soil
    for offset,name in enumerate(('SoilGrid','Imprints')):
        vals[name]=(expression(mat,unreal.MaterialExpressionTextureObjectParameter,-1650,-680-offset*244,
                                texture=soil,sampler_type=st.SAMPLERTYPE_MASKS,parameter_name=name),'')
    vals['Center']=(expression(mat,unreal.MaterialExpressionVectorParameter,-1640,-1300,
                               parameter_name='PrintCenter',default_value=unreal.LinearColor(0,0,0,0)),'RGB')
    vals['GridActive']=(parameter(mat,'GridActive',0.,-1550),'')
    vals['Span']=(parameter(mat,'PrintSpan',2133.33,-1720),'')
    base='''
        float2 at=(Site.xy*.02+240.5)/481.;
        float4 soil=SoilGrid.SampleLevel(SoilGridSampler,saturate(at),0);
        float2 maskUV=(Site.xy-Center.xy)/Span+.5;
        float2 offset=abs(maskUV-.5);
        float inside=GridActive*(1.-smoothstep(.465,.497,max(offset.x,offset.y)));
        float stepDepth=Imprints.SampleLevel(ImprintsSampler,saturate(maskUV),0).r*inside;
        float marks=GridActive*dot(soil.ba,float2(.37,.71));
        float mud=lerp(Wet,soil.r,GridActive);
        float frozen=lerp(Ice,soil.g,GridActive);
        float2 q=UV*.29;
        float waves=cos(dot(q,float2(.612,.29))+sin(q.y*1.49))*.46+
                   sin(q.y*2.39+q.x*.67+sin(q.x*.43))*.32+
                   sin(q.x*7.3+cos(q.y*6.1))*.22;
        float outer=smoothstep(10800.,12030.,length(Site.xy));
        float2 u=UV*1.71;
        float swell=cos(u.x*1.6+u.y*1.3+sin(u.y*.73))*.53+
                    sin(u.y*2.2+sin(u.x*3.1+u.y*1.13))*.39;
        float trench=.54-.29*waves-.2*swell+.125*Ruts.y+.19*(.5-Packed.r)+marks*.41+.64*stepDepth;
        float earth=saturate(.09+.24*outer+.17*waves+.16*swell+mud*.61+.35*stepDepth);
        float water=mud*smoothstep(.48,.79,trench+mud*.19);
        float frost=saturate(frozen*(1.27-.35*swell+.24*waves-.25*Detail.x)-.045-.64*stepDepth);
    '''
    calc(mat,base+'''
        float3 sand=Rock*float3(1.14,.86,.69)*(.85+.23*Packed.r);
        float3 disturbed=lerp(sand,Clay*float3(1.7,1.44,1.29),earth);
        float3 dirt=disturbed*(.95+.13*waves+.05*swell)*(1.-.54*mud-.22*water);
        float3 snow=float3(.72,.805,.91)*(.88+Ruts.g*.16+.095*Detail.r);
        return lerp(dirt,snow,frost)*(1.-.44*stepDepth-.15*marks);
    ''',vals,ct.CMOT_FLOAT3,mp.MP_BASE_COLOR,0)
    calc(mat,base+'''
        return lerp(lerp(.25+.65*Packed.g-.17*mud,.067,water),lerp(.27,.69,frost),frozen);
    ''',vals,ct.CMOT_FLOAT1,mp.MP_ROUGHNESS,340)
    calc(mat,base+'''
        float2 position=Site.xy*.024;
        float2 cell=floor(position);
        float hash=frac(sin(dot(cell,float2(41.75,7.43)))*5871.714);
        float2 delta=frac(position)-.5+float2(hash-.5,frac(hash*71.5)-.5)*.35;
        float age=frac(Seconds*2.15+hash);
        float strip=length(delta)-age*.336;
        float ring=sin(strip*119.)*exp(-abs(strip)*28.)*(1.-age)*Rain;
        float2 dry=lerp(Detail.xy,Ruts.xy,earth);
        float2 pools=lerp(dry*.93,Detail.xy*.033+ring*normalize(delta+.0001)*.21,water);
        float2 dx=float2(.000977,0.);
        float a=Imprints.SampleLevel(ImprintsSampler,saturate(maskUV+dx),0).r;
        float b=Imprints.SampleLevel(ImprintsSampler,saturate(maskUV-dx),0).r;
        float c=Imprints.SampleLevel(ImprintsSampler,saturate(maskUV+dx.yx),0).r;
        float d=Imprints.SampleLevel(ImprintsSampler,saturate(maskUV-dx.yx),0).r;
        float2 slope=float2(a-b,c-d)*inside*.55*(1.-.58*water);
        return normalize(float3(pools*(1.-.53*frost)+slope,max(.42,Detail.z)));
    ''',vals,ct.CMOT_FLOAT3,mp.MP_NORMAL,670)
    assert lib.connect_material_property(vals['Packed'][0],'R',mp.MP_AMBIENT_OCCLUSION)
    assert assets.save_loaded_asset(mat,False)
unreal.log('FORUM MATERIALS READY')

