"""Build local one-shot Niagara systems using UE's lightweight burst template."""
import unreal as u

folder = "/Game/BBAEBIUS/Generated/Particles"
template = "/Niagara/DefaultAssets/Templates/Systems/DirectionalBurstLightweight"
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
lib = u.MaterialEditingLibrary


def prop(obj, **values):
    for field, value in values.items():
        obj.set_editor_property(field, value)


def surface(label, sand):
    name = "M_" + label
    path = folder + "/" + name
    if assets.does_asset_exist(path):
        return assets.load_asset(path)
    m = tools.create_asset(name, folder, u.Material, u.MaterialFactoryNew())
    prop(m, blend_mode=u.BlendMode.BLEND_TRANSLUCENT if sand else u.BlendMode.BLEND_ADDITIVE,
         shading_model=u.MaterialShadingModel.MSM_UNLIT, two_sided=True,
         used_with_niagara_sprites=True)
    uv = lib.create_material_expression(m, u.MaterialExpressionTextureCoordinate, -760, 20)
    t = lib.create_material_expression(m, u.MaterialExpressionParticleRelativeTime, -760, 260)

    def shader(formula, value_type, output, y):
        n = lib.create_material_expression(m, u.MaterialExpressionCustom, -400, y)
        pin_uv, pin_age = u.CustomInput(), u.CustomInput()
        prop(pin_uv, input_name="Coord")
        prop(pin_age, input_name="Life")
        prop(n, code=formula, output_type=value_type, inputs=[pin_uv, pin_age])
        assert lib.connect_material_expressions(uv, "", n, "Coord")
        assert lib.connect_material_expressions(t, "", n, "Life")
        assert lib.connect_material_property(n, "", output)

    shader("return lerp(float3(.58,.35,.16),float3(.85,.65,.37),Life);" if sand else
           "return lerp(float3(14.,6.,1.4),float3(4.,.41,.06),saturate(Life*1.33));",
           u.CustomMaterialOutputType.CMOT_FLOAT3, u.MaterialProperty.MP_EMISSIVE_COLOR, 0)
    dust = """
    float2 p=(Coord-.5)*2.;
    float h=sin(p.x*7.+Life*4.)*cos(p.y*8.-Life*5.)*.135;
    h+=sin(p.x*17.+p.y*13.+Life*5.)*.063;
    float edge=saturate(1.-dot(p,p)+h);
    return .23*edge*edge*saturate(1.-Life)*smoothstep(0.,.09,Life);
    """
    flash = """
    float2 p=abs(Coord-.5)*2.;
    return pow(saturate(1.-p.x),2.)*saturate(1.-p.y*p.y)*(1.-Life);
    """
    shader(dust if sand else flash,u.CustomMaterialOutputType.CMOT_FLOAT1,u.MaterialProperty.MP_OPACITY,260)
    assert assets.save_loaded_asset(m)
    return m


def uniform(module, key, low, high):
    item = module.get_editor_property(key)
    code = "(Mode=UniformRange,Min=%f,Max=%f,ChannelConstantsAndRanges=(%f,%f))" % (low,high,low,high)
    item.import_text(code)
    module.set_editor_property(key,item)


def make(label, sand):
    name = "NS_" + label
    path = folder + "/" + name
    if assets.does_asset_exist(path):
        return
    mat = surface(label,sand)
    system = tools.duplicate_asset(name,folder,u.load_asset(template))
    prefix = system.get_path_name()+":"
    edits = set()
    for obj in u.ObjectIterator():
        if not u.SystemLibrary.get_path_name(obj).startswith(prefix):
            continue
        cls = obj.get_class().get_name()
        if cls=="NiagaraStatelessEmitter":
            slots = obj.get_editor_property("spawn_infos")
            assert len(slots)==1
            spec = slots[0].get_editor_property("amount")
            n = 11 if sand else 28
            spec.import_text("(Mode=UniformConstant,Min=%d,Max=%d)" % (n,n))
            prop(slots[0], amount=spec)
            prop(obj, spawn_infos=slots)
            edits.add("count")
        if cls=="NiagaraSpriteRendererProperties":
            prop(obj, material=mat)
            edits.add("renderer")
        if cls.endswith("_InitializeParticle"):
            uniform(obj,"lifetime_distribution",.27 if sand else .085,.52 if sand else .26)
            item=obj.get_editor_property("sprite_size_distribution")
            lo,hi = (14,34) if sand else (.55,1.25)
            a,b = (12,25) if sand else (4,14)
            item.import_text("(Mode=NonUniformRange,Min=(X=%f,Y=%f),Max=(X=%f,Y=%f),ChannelConstantsAndRanges=(%f,%f,%f,%f))" %
                             (lo,a,hi,b,lo,a,hi,b))
            prop(obj,sprite_size_distribution=item)
            edits.add("init")
        if cls.endswith("_AddVelocity"):
            uniform(obj,"cone_velocity_distribution",29 if sand else 180,96 if sand else 510)
            prop(obj,cone_angle=82.0 if sand else 62.0)
            edits.add("velocity")
    if len(edits)!=4:
        raise ValueError(edits)
    assert assets.save_loaded_asset(system)
    u.log("Arena burst created "+name)


def ensure():
    make("SandKick",True)
    make("BladeSpark",False)


if __name__=="__main__":
    ensure()
