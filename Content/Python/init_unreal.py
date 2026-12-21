"""Generate the runtime surface on first open, including on the build machine."""
import unreal as ue

folder = '/Game/BBAEBIUS/Generated'
name = 'M_ArenaVertex'
assets = ue.EditorAssetLibrary
lib = ue.MaterialEditingLibrary

def make_surface():
    mat = ue.AssetToolsHelpers.get_asset_tools().create_asset(
        name, folder, ue.Material, ue.MaterialFactoryNew())
    mat.set_editor_property('two_sided', True)
    def node(kind,x,y):
        return lib.create_material_expression(mat, kind, x, y)
    color = node(ue.MaterialExpressionVertexColor,-980,0)
    pos = node(ue.MaterialExpressionWorldPosition,-980,220)

    def shader(code, pins, output, prop, y):
        n = node(ue.MaterialExpressionCustom,-470,y)
        inputs = []
        for key, source, channel in pins:
            pin = ue.CustomInput()
            pin.set_editor_property('input_name',key)
            inputs.append(pin)
        n.set_editor_property('inputs',inputs)
        n.set_editor_property('code',code)
        n.set_editor_property('output_type',output)
        for key, source, channel in pins:
            assert lib.connect_material_expressions(source,channel,n,key)
        assert lib.connect_material_property(n,'',prop)

    scalar = ue.CustomMaterialOutputType.CMOT_FLOAT1
    tag = [('Tag',color,'A')]
    shader('return saturate((Tag-0.36)*1.6);',tag,scalar,ue.MaterialProperty.MP_METALLIC,170)
    shader('return lerp(0.84,0.31,saturate((Tag-0.34)*1.7));',tag,scalar,ue.MaterialProperty.MP_ROUGHNESS,350)
    shader("""
    struct Terrain {
        float hash(float2 v){
            float3 p=frac(v.xyx*float3(.1031,.1030,.0973));
            p+=dot(p,p.yzx+33.33);
            return frac((p.x+p.y)*p.z);
        }
        float noise(float2 p){
            float2 f=frac(p), q=floor(p);
            f=f*f*(3.-2.*f);
            return lerp(lerp(hash(q),hash(q+float2(1,0)),f.x),
                        lerp(hash(q+float2(0,1)),hash(q+1),f.x),f.y);
        }
    } t;
    float3 w=(float3)Location;
    float2 p=w.xy + w.z*float2(.42,1.1);
    float3 c=TintRGB;
    if(Tag<.34){
        float fine=t.noise(p*.51), grain=t.noise(p*.11), rock=t.noise(p*.018);
        c*=.58+.30*grain+.24*fine+.28*rock;
        if(abs(Tag-.15)<.02){
            float d=length(w.xy)+grain*1.4;
            float stripe=min(abs(d-1030.),abs(d-1008.));
            float dust=t.noise(p*.003);
            c*=.65+.65*dust+.38*(fine-.5);
            c*=1.-.19*smoothstep(.73,.86,t.noise(p*.045+grain*.5));
            c=lerp(c,float3(.90,.71,.48),(1.-smoothstep(2.,6.,stripe))*(.22+.63*grain));
        }
    }
    return c;
    """,tag+[('Location',pos,''),('TintRGB',color,'')],ue.CustomMaterialOutputType.CMOT_FLOAT3,
           ue.MaterialProperty.MP_BASE_COLOR,-110)
    # The cooker compiles this graph for the target RHI.
    assert assets.save_loaded_asset(mat)
    ue.log('BBAEBIUS arena surface generated')

if '-game' not in ue.SystemLibrary.get_command_line().lower().split() and not assets.does_asset_exist(folder + '/' + name):
    make_surface()

if '-game' not in ue.SystemLibrary.get_command_line().lower().split():
    import arena_pbr
    arena_pbr.ensure()
    import arena_fx
    arena_fx.ensure()
