"""Generate the arena material in editor or via PythonScript commandlet."""
import unreal

folder = '/Game/BBAEBIUS/Generated'
name = 'M_ArenaVertex'
assets = unreal.EditorAssetLibrary
if not assets.does_asset_exist(folder + '/' + name):
    mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        name, folder, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property('two_sided', True)
    lib = unreal.MaterialEditingLibrary

    def node(kind, x, y):
        return lib.create_material_expression(mat, kind, x, y)

    color = node(unreal.MaterialExpressionVertexColor, -840, 0)
    position = node(unreal.MaterialExpressionWorldPosition, -840, 220)
    grain = node(unreal.MaterialExpressionCustom, -490, 0)
    pins = []
    for key in ['Albedo', 'Pos']:
        pin = unreal.CustomInput()
        pin.set_editor_property('input_name', key)
        pins.append(pin)
    grain.set_editor_property('inputs', pins)
    grain.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    grain.set_editor_property('code', """
        float2 co = Pos.xy + Pos.z * float2(.57,.74);
        float sum=0;
        float2 f=co*.018;
        [unroll] for (int j=0;j<5;j++) {
            float2 q=floor(f), w=frac(f); w=w*w*(3.-2.*w);
            float4 p=frac((q.x+float4(0,1,0,1))*.1031+(q.y+float4(0,0,1,1))*.11369);
            p*=p+33.33; p=frac(p*(p+p));
            sum+=lerp(lerp(p.x,p.y,w.x),lerp(p.z,p.w,w.x),w.y)-.5;
            f=f*3.21+15.;
        }
        float sand = 1.-smoothstep(0.5,1.2,abs(Pos.z));
        float radius=length(Pos.xy);
        float rings=1.-smoothstep(1.0,2.0,min(abs(radius-985.),abs(radius-1000.)));
        float grit=frac(52.982*frac(dot(floor(co*1.35),float2(.06711056,.00583715))))-.5;
        return Albedo * (1.+sum*lerp(.092,.26,sand)+grit*lerp(.04,.34,sand)-sand*rings*.36);
    """)
    assert lib.connect_material_expressions(color, '', grain, 'Albedo')
    assert lib.connect_material_expressions(position, '', grain, 'Pos')
    assert lib.connect_material_property(grain, '', unreal.MaterialProperty.MP_BASE_COLOR)
    lib.connect_material_property(color, 'A', unreal.MaterialProperty.MP_METALLIC)
    rough = node(unreal.MaterialExpressionLinearInterpolate, -340, 340)
    rough.set_editor_property('const_a', .84)
    rough.set_editor_property('const_b', .19)
    lib.connect_material_expressions(color, 'A', rough, 'Alpha')
    lib.connect_material_property(rough, '', unreal.MaterialProperty.MP_ROUGHNESS)
    if '-nullrhi' not in unreal.SystemLibrary.get_command_line().lower():
        lib.recompile_material(mat)
    assets.save_loaded_asset(mat)

def master(name):
    if assets.does_asset_exist(folder + '/' + name):
        return None
    result = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        name, folder, unreal.Material, unreal.MaterialFactoryNew())
    result.set_editor_property('two_sided', True)
    return result

lib = unreal.MaterialEditingLibrary
mp = unreal.MaterialProperty

def expression(mat, kind, x, y, **attributes):
    obj = lib.create_material_expression(mat, kind, x, y)
    for key, value in attributes.items():
        obj.set_editor_property(key, value)
    return obj

def calc(mat, formula, sources, kind, pin, y):
    inputs = []
    for name in sources:
        item = unreal.CustomInput()
        item.set_editor_property('input_name', name)
        inputs.append(item)
    obj = expression(mat, unreal.MaterialExpressionCustom, -350, y,
                     inputs=inputs, output_type=kind, code=formula)
    for name, (source, channel) in sources.items():
        assert lib.connect_material_expressions(source, channel, obj, name)
    assert lib.connect_material_property(obj, '', pin)

def metal():
    mat = master('M_Patina')
    if mat is None:
        return
    tint = expression(mat, unreal.MaterialExpressionVertexColor, -1150, -150)
    def sample(suffix, kind, v):
        path = '/Game/Headland/Sources/T_rusty_metal_03_' + suffix
        texture = assets.load_asset(path)
        assert texture, path
        return expression(mat, unreal.MaterialExpressionTextureSample, -900, v,
                          texture=texture, sampler_type=kind)
    diffuse = sample('D_59302a', unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, 0)
    bumps = sample('N_66f584', unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL, 380)
    calc(mat, """
        float wear=dot(Dust,float3(.33,.5,.17));
        float3 base=Tint*(.55+1.6*saturate(wear*2.2));
        return lerp(base, Dust*float3(.82,.62,.46),.19*(1.-wear));
        """, {'Tint': (tint,''), 'Dust': (diffuse,'RGB')},
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,mp.MP_BASE_COLOR,0)
    calc(mat, 'return .28 + (1.-Metal)*.36 + saturate(1.-Dust.g*3.)*.155;',
        {'Metal': (tint,'A'), 'Dust': (diffuse,'RGB')},
        unreal.CustomMaterialOutputType.CMOT_FLOAT1,mp.MP_ROUGHNESS,300)
    calc(mat, 'return normalize(lerp(float3(0.,0.,1.),Weather,.48));',
        {'Weather':(bumps,'RGB')},unreal.CustomMaterialOutputType.CMOT_FLOAT3,mp.MP_NORMAL,620)
    assert lib.connect_material_property(tint,'A',mp.MP_METALLIC)
    assets.save_loaded_asset(mat)

def light():
    mat = master('M_Cinders')
    if mat is None:
        return
    mat.set_editor_property('blend_mode', unreal.BlendMode.BLEND_ADDITIVE)
    mat.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    col = expression(mat, unreal.MaterialExpressionVertexColor,-800,-80)
    uv = expression(mat, unreal.MaterialExpressionTextureCoordinate,-800,300)
    calc(mat, 'float2 d=UV*2.-1.; float edge=saturate(1.-dot(d,d)); return Tint*edge*edge*(.4+Power*19.);',
         {'UV':(uv,''),'Tint':(col,''),'Power':(col,'A')},unreal.CustomMaterialOutputType.CMOT_FLOAT3,mp.MP_EMISSIVE_COLOR,0)
    assets.save_loaded_asset(mat)

if assets.does_asset_exist('/Game/Headland/Sources/T_rusty_metal_03_D_59302a'):
    metal()
    light()
