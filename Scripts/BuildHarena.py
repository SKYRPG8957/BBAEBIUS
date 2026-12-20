"""Bake original stadium materials from the local team surfaces in UE 5.9.

Only generated assets bearing this script's names are updated. Texture data is
neither exported nor modified. Run as a PythonScript commandlet before cooking.
"""
import unreal

root = '/Game/BBAEBIUS/Generated'
assets = unreal.EditorAssetLibrary
lib = unreal.MaterialEditingLibrary
mp = unreal.MaterialProperty
out = unreal.CustomMaterialOutputType
sampler = unreal.MaterialSamplerType


def material(name, two_sided=False):
    path = root + '/' + name
    if assets.does_asset_exist(path):
        mat = assets.load_asset(path)
        assert isinstance(mat, unreal.Material)
        lib.delete_all_material_expressions(mat)
    else:
        mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            name, root, unreal.Material, unreal.MaterialFactoryNew())
    assert mat
    mat.set_editor_property('two_sided', two_sided)
    return mat


def node(mat, kind, x, y, **kw):
    obj = lib.create_material_expression(mat, kind, x, y)
    for key, value in kw.items():
        obj.set_editor_property(key, value)
    return obj


def custom(mat, sources, formula, prop, kind, y):
    pins = []
    for key in sources:
        pin = unreal.CustomInput()
        pin.set_editor_property('input_name', key)
        pins.append(pin)
    block = node(mat, unreal.MaterialExpressionCustom, -480, y,
                 inputs=pins, output_type=kind, code=formula)
    for key, (source, channel) in sources.items():
        assert lib.connect_material_expressions(source, channel, block, key), key
    assert lib.connect_material_property(block, '', prop)


def scalar(mat, name, y, default=0.):
    return (node(mat, unreal.MaterialExpressionScalarParameter, -1530, y,
                 parameter_name=name, default_value=default), '')


def save(mat):
    lib.layout_material_expressions(mat)
    assert assets.save_loaded_asset(mat, False)
    unreal.log("ARENA_BAKE " + mat.get_name())


# Continuous world-space variation and filtered detail. Avoid fract() in UVs
# fed to hardware samplers. Discontinuous derivatives produce visible mip seams.
NOISE = """
struct FGranules {
    float hash(float2 p){
        float3 a=frac(float3(p.xyx)*float3(.1031,.1030,.0973));
        a+=dot(a,a.yzx+33.33);
        return frac((a.x+a.y)*a.z);
    }
    float value(float2 p){
        float2 i=floor(p),u=frac(p);
        u=u*u*(3.-2.*u);
        return lerp(lerp(hash(i),hash(i+float2(1,0)),u.x),
                    lerp(hash(i+float2(0,1)),hash(i+1.),u.x),u.y);
    }
    float2 twist(float2 p){
        return float2(.635*p.x+.7725*p.y,.635*p.y-.7725*p.x);
    }
};
FGranules grain;
"""
SAND = NOISE + """
float2 xy=Site.xy;
float2 m=xy*.01;
float footprintX=length(ddx(xy)),footprintY=length(ddy(xy));
float px=lerp(min(footprintX,footprintY),max(footprintX,footprintY),.24);
float2 drift=float2(grain.value(m*.087),grain.value(17.4+m*.113))-.5;
float2 g=grain.twist(m+drift*3.7);
float broad=grain.value(g*.151+8.12);
float dune=grain.value(m*.421+drift*3.9);
float mixed=grain.value(g*1.37+drift);
float loam=grain.value(m*3.13+drift*9.52);
// A single 4K tile represents 4.8 m of sand. Two smaller grains break
// repetition. A slow warp is continuous across mesh and sector boundaries.
float2 tear=float2(grain.value(m*.362),grain.value(m*.294+3.43))-.5;
float2 u=grain.twist(m)*.2084+drift*.63+tear*.124;
float2 v=m*.412+grain.twist(drift)*.77+tear*.159+14.91;
float2 fine=grain.twist(g)*1.057+tear*.238;
float mask=smoothstep(.17,.82,dune*.51+broad*.38+mixed*.21);
float blend=smoothstep(.21,.74,loam*.24+mixed*.56+dune*.20);
float3 a=Texture2DSample(BaseA,BaseASampler,u).rgb;
float3 b=Texture2DSample(BaseA,BaseASampler,v).rgb;
float3 c=Texture2DSample(BaseB,BaseBSampler,fine).rgb;
float2 n1=Texture2DSample(Relief,ReliefSampler,u).rg*2.-1.;
float2 n2=Texture2DSample(Relief,ReliefSampler,v).rg*2.-1.;
float2 n3=Texture2DSample(FineN,FineNSampler,fine).rg*2.-1.;
float3 packed=Texture2DSample(Packed,PackedSampler,v).rgb;
float2 uv=(xy-Window.xy)/2048.+.5;
float zone=(1.-smoothstep(.414,.487,max(abs(uv.x-.5),abs(uv.y-.5))))*Window.z;
float4 track=Texture2DSampleLevel(Tread,TreadSampler,uv,0);
float imprint=track.b*zone;
float2 ridge=(track.rg*2.-1.)*zone;
float raised=(1.-track.a)*zone;
float2 d=xy+drift*28.;
float2 rake=float2(dot(d,float2(.815,.579)),dot(d,float2(-.579,.815)));
float wind=rake.x*.381+sin(.063*rake.y+1.8*dune)*1.48+mixed*5.1+loam*2.3;
float ripple=(.5+.5*sin(wind))*(.5+.5*sin(wind+.97));
float swept=(1.-smoothstep(1.12,5.7,px))*smoothstep(.21,.81,loam*.67+.33*dune);
float margin=smoothstep(100.,119.,length(m));
float trackway=length(m)+drift.y*2.3+(loam-.5)*.34;
float course=1.-smoothstep(.35,1.91,abs(trackway-115.3));
float grit=grain.value(xy*3.95)*(1.-smoothstep(.085,.48,px));
float seed=grain.hash(floor(xy*6.49))-.5;
float visible=1.-smoothstep(.068,.32,px);
float gritShadow=(grit-.5*(1.-smoothstep(.085,.48,px)))*.51+seed*visible*.37;
// Avoid a colour-wash appearance once the grain is below pixel resolution.
// Coarse broken clods and pale grit remain visible in a grazing or wide shot.
float crumb=(grain.value(xy*.716+4.1)-.5)*(1.-smoothstep(.57,2.22,px));
float clod=(grain.value(xy*.239+28.317)-.5)*(1.-smoothstep(1.38,6.5,px));
float fleck=(grain.value(xy*.0913+14.1)-.5)*(1.-smoothstep(4.1,14.2,px));
float mottle=(grain.value(xy*.0471+13.73)-.5)*(1.-smoothstep(8.7,29.,px));
float aggregate=crumb*.49+clod*.38+fleck*.24+mottle*.12;
float2 eroded=m+drift*2.+tear*.32;
float mark=grain.value(eroded*1.24+float2(4.,37.));
float wear=smoothstep(.57,.74,mark+.18*aggregate)*smoothstep(.37,.58,mixed);
float2 lane=grain.twist(eroded);
float scar=abs(frac(lane.x*.514+grain.value(lane*.31))-.5)*2.;
float dragged=(1.-smoothstep(.013,.051,scar))*smoothstep(.53,.76,grain.value(lane*.53))*(1.-smoothstep(2.,14.,px));
float cavity=.36*broad+.26*dune+.24*mixed+.14*loam;
// Rain darkens most sand; reflections accumulate only in scattered low spots.
float depression=1.-cavity+.092*(loam-.5)+.088*(grain.value(m*5.21)-.5)+.127*imprint;
float valley=clamp(-Site.z*.065,-.14,.15);
float water=Wet*smoothstep(.626,.763,depression+.084*Wet+valley);
float frost=saturate(Ice*(1.19+.32*(loam-.5)+.62*(mixed-.5)-.39*imprint)-.027);
float rut=saturate(.34*course+margin*.36+.52*imprint+.29*(1.-mask)+.14*(1.-mixed));
"""

def sand():
    mat = material('M_HarenaDunes')
    pins = {
        'Site': (node(mat, unreal.MaterialExpressionWorldPosition, -1510, 0), ''),
        'Wet': scalar(mat, 'Wetness', 185), 'Ice': scalar(mat, 'Ice', 290),
        'Rain': scalar(mat, 'Rain', 410), 'Clock': scalar(mat, 'Seconds', 510),
        'Window': (node(mat, unreal.MaterialExpressionVectorParameter, -1470, 630,
                        parameter_name='TrackOrigin', default_value=unreal.LinearColor(0., 0., 0., 0.)), ''),
    }
    sand_dir = root + '/Surfaces/T_Sand_'
    coast_dir = '/Game/Headland/Sources/T_coast_sand_03_'
    # StageCast users may only have the source scan. The full Studio pack
    # supplies its 4K treatment in addition to these original Headland maps.
    missing = {'D': 'D_9b096d', 'N': 'N_42e3e6', 'ARM': 'A_9dbe5d'}
    for key, suffix, kind in [
        ('BaseA', sand_dir+'D', sampler.SAMPLERTYPE_COLOR),
        ('BaseB', coast_dir+'D_9b096d', sampler.SAMPLERTYPE_COLOR),
        ('Relief', sand_dir+'N', sampler.SAMPLERTYPE_NORMAL),
        ('FineN', coast_dir+'N_42e3e6', sampler.SAMPLERTYPE_NORMAL),
        ('Packed', sand_dir+'ARM', sampler.SAMPLERTYPE_MASKS),
        ('Tread', sand_dir+'ARM', sampler.SAMPLERTYPE_MASKS),
    ]:
        if suffix.startswith(sand_dir) and not assets.does_asset_exist(suffix):
            suffix = coast_dir + missing[suffix[len(sand_dir):]]
        texture = assets.load_asset(suffix)
        assert texture, suffix
        if kind == sampler.SAMPLERTYPE_MASKS and suffix.startswith(coast_dir):
            if texture.get_editor_property('compression_settings') != unreal.TextureCompressionSettings.TC_MASKS:
                kind = sampler.SAMPLERTYPE_LINEAR_COLOR
        param = key == 'Tread'
        expr = unreal.MaterialExpressionTextureObjectParameter if param else unreal.MaterialExpressionTextureObject
        tex = node(mat, expr, -2030, 240*(len(pins)-6), texture=texture, sampler_type=kind)
        if param:
            tex.set_editor_property('parameter_name', 'TrackMap')
        pins[key] = (tex, '')
    custom(mat, pins, SAND + """
        float3 photo=lerp(lerp(a,b,.11+.68*blend),c,.21);
        float luminance=dot(photo,float3(.27,.57,.16));
        float grainTone=clamp(.295+3.24*luminance,.38,1.49);
        float3 warm=lerp(float3(.329,.203,.102),float3(.506,.361,.213),.10+.83*mask);
        float3 clay=float3(.209,.134,.071);
        float3 soil=lerp(warm,clay,rut*.76);
        soil*=grainTone*(.74+.29*packed.r);
        soil*=max(.25,.89+.103*mixed+.115*loam+gritShadow+aggregate*.76-.185*swept*ripple);
        float pale=smoothstep(.195,.37,crumb+.36*clod);
        float scatter=smoothstep(.28,.49,clod+fleck*.27);
        soil=lerp(soil,soil*float3(1.38,1.51,1.68),pale*.49);
        soil*=1.-scatter*.26;
        // Dry crests catch the light; compacted lows hold ochre and moisture.
        soil*=1.-.129*wear-.155*dragged-.56*valley;
        soil*=lerp(float3(.897,.828,.728),float3(1.09,1.067,1.01),
                   smoothstep(.20,.78,.44*broad+.42*dune+.14*loam));
        soil*=1.-.35*Wet-.21*water-.39*imprint+.36*raised;
        float3 snow=float3(.75,.817,.874)*(.84+.17*cavity+.18*gritShadow-.16*imprint);
        return lerp(soil,snow,frost);
        """, mp.MP_BASE_COLOR, out.CMOT_FLOAT3, 0)
    custom(mat, pins, SAND + """
        float dry=clamp(.858+.093*packed.g+.055*(loam-.5)-.078*rut,.77,.97);
        return lerp(lerp(dry-.16*Wet,.13+.065*mixed,water),.54+.25*frost,Ice);
        """, mp.MP_ROUGHNESS, out.CMOT_FLOAT1, 320)
    custom(mat, pins, SAND + """
        float2 normal=lerp(float2(.635*n1.x-.7725*n1.y,.7725*n1.x+.635*n1.y),n2,blend);
        normal=normal*.85+n3*.34;
        // Slopes derived from the local grain height, no fake sparkle in the distance.
        float2 uvGrit=xy*.89;
        float base=grain.value(uvGrit);
        float2 slope=base-float2(grain.value(uvGrit+float2(.33,0)),grain.value(uvGrit+float2(0,.33)));
        normal+=slope*.48*(1.-smoothstep(.41,1.43,px));
        normal+=float2(.815,.579)*cos(wind)*.108*swept;
        normal+=float2(seed,grain.hash(floor(xy*6.49)+38.2)-.5)*visible*.28;
        float3 geom=cross(ddx(Site.xyz),ddy(Site.xyz));
        float2 grade=geom.xy/((geom.z<0.?-1.:1.)*max(abs(geom.z),1e-5));
        normal+=clamp(grade,-.145,.145)*.84;
        normal+=ridge*1.17;
        float2 drop=xy*.047;
        float pulse=frac(Clock*1.53+grain.hash(floor(drop)));
        float2 local=frac(drop)-.5;
        float ring=(1.-smoothstep(.012,.066,abs(length(local)-pulse*.47)))*(1.-pulse);
        float2 gloss=normalize(local+.0001)*ring*Rain*.28;
        normal=lerp(normal,.023*normal+gloss,water);
        return normalize(float3(normal*(1.-frost*.47),1.));
        """, mp.MP_NORMAL, out.CMOT_FLOAT3, 640)
    custom(mat, pins, SAND + """
        return lerp(.105+.105*Wet,.425,water)*(1.-frost*.37);
        """, mp.MP_SPECULAR, out.CMOT_FLOAT1, 800)
    # Vertex displacement in centimetres. A shallow raised lip uses the
    # inverse alpha channel so the untouched texture stays neutral.
    vertex = {name: pins[name] for name in ('Site', 'Tread', 'Window', 'Wet', 'Ice')}
    custom(mat, vertex, NOISE + """
        float2 xy=Site.xy;
        float2 uv=(xy-Window.xy)/2048.+.5;
        float influence=(1.-smoothstep(.414,.487,max(abs(uv.x-.5),abs(uv.y-.5))))*Window.z;
        float4 trace=Texture2DSampleLevel(Tread,TreadSampler,uv,0);
        float relief=grain.value(xy*.0141)*.49+grain.value(grain.twist(xy)*.043)*.28
                    +grain.value(xy*.132)*.23-.47;
        float2 axis=grain.twist(xy);
        float ripple=sin(.31*axis.x+1.41*sin(.032*axis.y)+5.*grain.value(xy*.012));
        float height=relief*(1.42-.46*Wet)+.104*ripple*(1.-Wet);
        height+=(1.-trace.a-trace.b)*(.94+.32*Ice)*influence;
        // SandRelief.h supplies the same displacement to Chaos. This mesh
        // recentres for close footprints, so sample absolute world positions.
        float x=xy.x, y=xy.y, r=length(xy);
        float across=y+41.*sin(x*.004)+17.*sin((x+y)*.011);
        float lane=abs(across);
        float wear=smoothstep(70.,345.,lane);
        float lip=smoothstep(165.,270.,lane)*(1.-smoothstep(270.,450.,lane));
        float gust=.0061*x-.0093*y+.81*sin(.0053*y+.002*x);
        float broad=.84*sin(.0041*x+.0036*y)+.63*sin(gust)+.47*sin(.0027*x-.0068*y+1.16*sin(.0037*x));
        float fine=(1.-smoothstep(845.,2930.,r))*(.34*sin(.027*across+gust)
            +.24*sin(.033*x-.019*y+1.22*sin(.014*y))+.105*sin(.069*x+.057*y+.51*sin(.038*across)));
        float banks=smoothstep(10080.,11800.,r)*(2.65+.78*sin(.009*x+.004*y));
        height+=(1.-smoothstep(11900.,12200.,r))*
            (broad*(.73+.42*wear)+fine+lip*(1.38+.46*sin(gust))+banks);
        return float3(0.,0.,height);
        """, mp.MP_WORLD_POSITION_OFFSET, out.CMOT_FLOAT3, 960)
    save(mat)


def heavens():
    mat = material('M_ArenaSky', True)
    mat.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property('is_sky', True)
    pins = {
        'ToEye': (node(mat, unreal.MaterialExpressionCameraVectorWS, -1050, -100), ''),
        'Storm': scalar(mat, 'Storm', 160), 'Clock': scalar(mat, 'Seconds', 290),
        'Flash': scalar(mat, 'Flash', 390)
    }
    custom(mat, pins, NOISE + """
        float3 ray=normalize(-ToEye);
        float3 sun=normalize(float3(.585,-.627,.515));
        float horizon=saturate(ray.z);
        float align=saturate(dot(sun,ray));
        float haze=pow(1.-horizon,3.18);
        float3 vault=lerp(float3(.074,.243,.542),float3(.744,.818,.809),haze);
        float2 u=ray.xy/(.135+horizon)*1.62+float2(Clock*.002,Clock*.003);
        float2 f=u;
        float cloud=0.,am=.535;
        [unroll] for(int j=0;j<6;++j){
            cloud+=am*grain.value(f);
            f=grain.twist(f)*2.13+float2(46.,1.7);
            am*=.483;
        }
        float body=smoothstep(.51-Storm*.22,.68-Storm*.17,cloud);
        float shadow=smoothstep(.56,.84,grain.value(u*1.06+float2(-.09,.15)));
        float3 lit=lerp(float3(1.27,1.18,1.02),float3(.451,.524,.661),shadow);
        vault=lerp(vault,lit,body*smoothstep(.005,.155,horizon));
        vault+=float3(1.31,1.03,.64)*(.59*pow(align,11.)+1.13*pow(align,183.)+10.*smoothstep(.99978,.99996,align));
        float3 grey=float3(.175,.24,.32)*(.7+.64*cloud);
        return lerp(vault,grey,Storm*.93)*1.22+Flash;
        """, mp.MP_EMISSIVE_COLOR, out.CMOT_FLOAT3, 0)
    save(mat)


def locks():
    mat = material('M_ArenaLocks')
    mat.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_HAIR)
    mat.set_editor_property('used_with_hair_strands', True)
    attr = node(mat, unreal.MaterialExpressionHairAttributes, -1420, -240)
    pins = {'Seed': (attr, 'Seed'), 'Along': (attr, 'U'), 'Wet': scalar(mat, 'Wetness', 185)}
    custom(mat, pins, """
        float tip=smoothstep(.22,.98,Along);
        float tone=(.74+.48*Seed)*(.82+.23*tip)*(1.-.37*Wet);
        return float3(.0093,.0056,.0037)*tone;
        """, mp.MP_BASE_COLOR, out.CMOT_FLOAT3, -120)
    custom(mat, pins, """
        // Broaden the crown highlight, fading back to the original finish at the tips.
        float crown=1.-smoothstep(.59,.88,Along);
        return lerp(.61,.48,Wet)+(Seed-.5)*.103+.25*crown;
        """, mp.MP_ROUGHNESS, out.CMOT_FLOAT1, 120)
    custom(mat, pins, """
        return .052+.05*Seed+.047*Wet;
        """, mp.MP_SPECULAR, out.CMOT_FLOAT1, 360)
    save(mat)


# Match Sand::standards at time zero. Reconstruct local cloth coordinates
# from the stitched rest mesh so the edging and the field move together.
STANDARD_WIND = """
if (Metal > 0.35) return float3(0,0,0); // the crossbar and end caps
const float arc = 6.28318530718 / 44.0;
float id = floor(atan2(Site.y, Site.x) / arc);
if (id < 0) id += 44;
float angle = (id + 0.48) * arc;
float2 radial = float2(cos(angle), sin(angle));
float2 side = float2(-radial.y, radial.x);
float span = dot(Site.xy, side);
float down = 1272.0 - Site.z;
float height = 366.0 + 28.0 * cos(id * 7.1);
float v = saturate(down / height);
float x = 0;
// The lower edge is scalloped and has lateral bias in the resting pose.
[unroll] for (int stepIndex=0; stepIndex<3; ++stepIndex) {
    x = (span - 13.5 * v*v * sin(id)) / 119.0;
    float hem = 45.0*x*x - 8.0*cos(x*9.42);
    float dx = -27.0 * v * sin(id) / 119.0;
    float dh = dx*(90.0*x + 75.36*sin(x*9.42));
    float slope = height - (4.0*hem+v*dh)*v*v*v;
    v = saturate(v-(height*v-hem*v*v*v*v-down)/max(slope, 32.0));
}
x = (span - 13.5 * v*v * sin(id)) / 119.0;
float phase = 5.0*x + id + 4.0*v;
float ripple = 19.0*x + 2.0*v;
float wave = 18.5*v*(sin(phase + Seconds*1.3)-sin(phase))
           + 4.7*(sin(ripple + Seconds*0.86)-sin(ripple));
float drag = 13.5*v*v*(sin(Seconds+id)-sin(id));
return float3((side*drag - radial*wave) * smoothstep(0.0,0.09,v), 0.0);
"""


def standards():
    mat = material('M_StandardWind', True)
    paint = node(mat, unreal.MaterialExpressionVertexColor, -1480, -180)
    pins = {
        'Site': (node(mat, unreal.MaterialExpressionWorldPosition, -1410, 560), ''),
        'Seconds': (node(mat, unreal.MaterialExpressionTime, -1410, 800), ''),
        'Metal': (paint, 'A'),
    }
    assert lib.connect_material_property(paint, '', mp.MP_BASE_COLOR)
    assert lib.connect_material_property(paint, 'A', mp.MP_METALLIC)
    custom(mat, {'Metal': (paint, 'A')}, 'return 0.84-0.65*Metal;',
           mp.MP_ROUGHNESS, out.CMOT_FLOAT1, 160)
    custom(mat, pins, STANDARD_WIND, mp.MP_WORLD_POSITION_OFFSET, out.CMOT_FLOAT3, 560)
    save(mat)


arguments = unreal.SystemLibrary.get_command_line().lower()
if '-arenasandonly' in arguments:
    sand()
elif '-arenaweaveonly' in arguments:
    standards()
else:
    sand()
    locks()
    heavens()
    standards()
