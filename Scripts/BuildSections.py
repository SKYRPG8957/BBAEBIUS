"""Build the cut variants on top of the team's existing dress materials.

Only generated variants are saved. The original materials, textures and
skeletal meshes remain unchanged. Coordinates use the 65-bone bind pose.
"""
import unreal

assets = unreal.EditorAssetLibrary
lib = unreal.MaterialEditingLibrary
folder = '/Game/BBAEBIUS/Generated/'
opacity = unreal.MaterialProperty.MP_OPACITY_MASK

# Pre-skinned local space keeps the two masks complementary while the live
# fighter continues into another action and the loose half follows Chaos.
# The arms hang outside the two legs in this skeleton's reference stance.
mask = """
float3 p=BindPoint.xyz;
float side=abs(p.y);
// Below the elbow the widest shorts vertices are 25.4 cm from centre,
// the nearest finger is 27.6 cm away. The axilla slopes into the back.
float armBorder=26.1-5.1*saturate((p.z-100.)/24.)+6.*saturate((p.z-126.)/12.);
armBorder+=clamp(p.x*.28,-1.25,1.7)*smoothstep(101.,114.,p.z)*(1.-smoothstep(120.,130.,p.z));
bool arm=(CUT_SKIN && p.z>56. && p.z<144. && side>armBorder);
bool leg=(!arm && p.z<94.);
int id=arm?(p.y<0.?0:1):(p.y<0.?2:3);
float4 edge=arm?(p.y<0.?LeftArm:RightArm):(p.y<0.?LeftLeg:RightLeg);
bool beyond=(arm||leg) && dot(edge.xyz,edge.xyz)>.25 && (dot(edge.xyz,p)+edge.w)>=0.;
bool lower=!arm && dot(Waist.xyz,Waist.xyz)>.25 && (dot(Waist.xyz,p)+Waist.w)>=0.;
if(HalfId<-.5) return (beyond||lower)?0.:1.;
if(HalfId>3.5) return (lower&&!beyond)?1.:0.;
return (beyond && abs(id-HalfId)<.25)?1.:0.;
"""


def make(original, name):
    # Sleeveless garments never belong to the arm or its detached half.
    expression = mask.replace('CUT_SKIN', 'true' if original == 'M_SkinShade' else 'false')
    path = folder + name
    fresh = not assets.does_asset_exist(path)
    mat = assets.duplicate_asset(folder + original, path) if fresh else assets.load_asset(path)
    assert isinstance(mat, unreal.Material)
    mat.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED)
    mat.set_editor_property('used_with_skeletal_mesh', True)
    mat.set_editor_property('used_with_morph_targets', True)

    def node(cls, x, y, **kw):
        expr = lib.create_material_expression(mat, cls, x, y)
        for prop, value in kw.items():
            expr.set_editor_property(prop, value)
        return expr

    def connect(src, output, dst, pin):
        assert lib.connect_material_expressions(src, output, dst, pin), (output, pin)

    block = lib.get_material_property_input_node(mat, opacity)
    if not isinstance(block, unreal.MaterialExpressionCustom):
        sources = {}
        bind = node(unreal.MaterialExpressionPreSkinnedPosition, -1860, 1020)
        interpolated = node(unreal.MaterialExpressionVertexInterpolator, -1410, 1020)
        connect(bind, '', interpolated, '')
        sources['BindPoint'] = interpolated
        for i, key in enumerate(('LeftArm', 'RightArm', 'LeftLeg', 'RightLeg', 'Waist')):
            y = 1250 + 270 * i
            plane = node(unreal.MaterialExpressionVectorParameter, -1900, y,
                         parameter_name='Cut' + key, default_value=unreal.LinearColor(0, 0, 0, 0))
            vector = node(unreal.MaterialExpressionAppendVector, -1380, y)
            connect(plane, '', vector, 'A')
            connect(plane, 'A', vector, 'B')
            sources[key] = vector
        sources['HalfId'] = node(unreal.MaterialExpressionScalarParameter, -1420, 2620,
                                 parameter_name='CutHalf', default_value=-1.)
        pins = []
        for key in sources:
            pin = unreal.CustomInput()
            pin.set_editor_property('input_name', key)
            pins.append(pin)
        block = node(unreal.MaterialExpressionCustom, -800, 1080, inputs=pins,
                     output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT1, code=expression)
        for key, source in sources.items():
            connect(source, '', block, key)
        assert lib.connect_material_property(block, '', opacity)
    block.set_editor_property('code', expression)
    lib.layout_material_expressions(mat)
    assert assets.save_loaded_asset(mat, False)
    unreal.log('ARENA_SECTION ' + name)


make('M_SkinShade', 'M_SectionSkin')
make('M_ClothShade', 'M_SectionCloth')
