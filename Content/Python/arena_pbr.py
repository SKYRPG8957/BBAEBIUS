"""Build the arena's tiled PBR materials from the vendored Poly Haven maps."""
from pathlib import Path
import unreal as u

art = Path(u.Paths.project_dir()).resolve() / "ArtSource"/"Surface"
dst = "/Game/BBAEBIUS/Generated/Stone"
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
lib = u.MaterialEditingLibrary
mp = u.MaterialProperty
kinds = dict(Sand="sand_01", Wall="large_sandstone_blocks", Marble="old_sandstone_02",
             Metal="metal_plate", Hide="brown_leather", Canvas="rough_linen")


def texture(name, channel):
    key = name + "_" + channel
    path = dst + "/" + key
    if not assets.does_asset_exist(path):
        task = u.AssetImportTask()
        for prop, value in dict(filename=str(art/(key+".jpg")), destination_path=dst,
                                save=True, automated=True).items():
            task.set_editor_property(prop, value)
        tools.import_asset_tasks([task])
    t = assets.load_asset(path)
    if not t:
        raise ValueError(path)
    flavor = {"Diffuse": "TC_DEFAULT", "arm": "TC_MASKS", "nor_dx": "TC_NORMALMAP"}[channel]
    t.set_editor_property("compression_settings", getattr(u.TextureCompressionSettings, flavor))
    t.set_editor_property("srgb", channel == "Diffuse")
    assets.save_loaded_asset(t)
    return t


def material(label, tile):
    name = "M_Pit_" + label + ("Honed" if label=="Metal" else "Smith" if label in ("Hide","Canvas") else "")
    if assets.does_asset_exist(dst + "/" + name):
        return
    tex = [texture(tile, key) for key in ("Diffuse", "arm", "nor_dx")]
    m = tools.create_asset(name, dst, u.Material, u.MaterialFactoryNew())
    m.set_editor_property("two_sided", True)

    def node(t, x, y, **fields):
        n = lib.create_material_expression(m, getattr(u, "MaterialExpression"+t), x, y)
        for field, value in fields.items():
            n.set_editor_property(field, value)
        return n

    def wire(a, b, pin, channel=""):
        assert lib.connect_material_expressions(a, channel, b, pin)

    def out(a, prop, channel=""):
        assert lib.connect_material_property(a, channel, prop)

    c, mask, norm = [node("TextureSample", -910, -120 + i*360, texture=t,
        sampler_type=getattr(u.MaterialSamplerType,"SAMPLERTYPE_"+kind))
        for i,(t,kind) in enumerate(zip(tex, ("COLOR","MASKS","NORMAL")))]
    vc = node("VertexColor",-900,-355)
    mix = node("Multiply",-590,-150)
    wire(c, mix, "A", "RGB")
    wire(vc, mix, "B")
    brightness = {"Canvas": 2.4, "Metal": 2.6, "Hide": 2.0, "Sand": 1.02, "Wall": 1.4, "Marble": 1.3}[label]
    exposure = node("Multiply",-330,-150,const_b=brightness)
    wire(mix,exposure,"A")
    if label in ("Metal", "Hide", "Canvas"):
        finish = node("LinearInterpolate",-150,-140,const_alpha=.66 if label=="Metal" else .48)
        wire(exposure,finish,"A")
        wire(vc,finish,"B")
        out(finish,mp.MP_BASE_COLOR)
    else:
        out(exposure,mp.MP_BASE_COLOR)
    if label=="Metal":
        # The plate scan is hammered. Preserve fine grain without breaking up the blade highlight.
        detail=node("LinearInterpolate",-240,440,const_alpha=.17)
        wire(node("Constant3Vector",-520,580,constant=u.LinearColor(0,0,1,1)),detail,"A")
        wire(norm,detail,"B","RGB")
        out(detail,mp.MP_NORMAL)
    else:
        out(norm,mp.MP_NORMAL,"RGB")
    out(mask,mp.MP_AMBIENT_OCCLUSION,"R")
    if label=="Metal":
        out(node("Constant",-330,55,r=.79),mp.MP_METALLIC)
        rough = node("Multiply",-330,190,const_b=.79)
        wire(mask,rough,"A","G")
        out(rough,mp.MP_ROUGHNESS)
    else:
        out(mask,mp.MP_ROUGHNESS,"G")
    assert assets.save_loaded_asset(m)
    u.log("Arena PBR "+name)


def ensure():
    for item in kinds.items():
        material(*item)
