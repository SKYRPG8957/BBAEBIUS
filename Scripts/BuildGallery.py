"""Bake GPU crowd motion and non-destructive actor colour variants."""
import unreal
from pathlib import Path
project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
exec((project/'Content/Python/init_unreal.py').read_text(encoding='utf-8-sig'))
# Use a new master so an existing project can keep its original M_Gallery.
mat = master('M_GalleryWave')
if mat:
    coord = expression(mat, unreal.MaterialExpressionTextureCoordinate, -1220, -220)
    uv = expression(mat, unreal.MaterialExpressionTextureCoordinate, -1220, 610, coordinate_index=1)
    dye = expression(mat, unreal.MaterialExpressionVertexColor, -1020, 380)
    face = expression(mat, unreal.MaterialExpressionTextureSample, -830, 610, texture=assets.load_asset(folder+'/Faces'))
    assert lib.connect_material_expressions(uv, '', face, 'UVs')
    seating = expression(mat, unreal.MaterialExpressionTextureCoordinate, -1220, 20, coordinate_index=2)
    # A dynamic material parameter has only its latest value. Supply the
    # preceding pose too so TSR can reproject animated shoulders and hands.
    def history(now, previous, channel, y):
        node = expression(mat, unreal.MaterialExpressionPreviousFrameSwitch, -900, y)
        current_pin, prior_pin = lib.get_material_expression_input_names(node)
        assert lib.connect_material_expressions(now, channel, node, current_pin)
        assert lib.connect_material_expressions(previous, channel, node, prior_pin)
        return node, ''

    clock = expression(mat, unreal.MaterialExpressionScalarParameter, -1440, -400,
                       parameter_name='Seconds', default_value=0.)
    last_clock = expression(mat, unreal.MaterialExpressionScalarParameter, -1440, -540,
                            parameter_name='PrevSeconds', default_value=0.)
    pins = {'W':(coord,''), 'Seating':(seating,''), 'Seconds':history(clock,last_clock,'',-420)}
    for i in range(5):
        y = -820-510*i
        value = expression(mat, unreal.MaterialExpressionVectorParameter, -1440, y,
                           parameter_name=f'Tier{i}', default_value=unreal.LinearColor(0,0,0,0))
        prior = expression(mat, unreal.MaterialExpressionVectorParameter, -1440, y-240,
                           parameter_name=f'PrevTier{i}', default_value=unreal.LinearColor(0,0,0,0))
        pins[f'Gesture{i}']=history(value,prior,'',y)
        pins[f'Stand{i}']=history(value,prior,'A',y-190)
    calc(mat, """
        float4 reaction=Seating.x<.5 ? float4(Gesture0.rgb,Stand0) :
                        Seating.x<1.5 ? float4(Gesture1.rgb,Stand1) :
                        Seating.x<2.5 ? float4(Gesture2.rgb,Stand2) :
                        Seating.x<3.5 ? float4(Gesture3.rgb,Stand3) : float4(Gesture4.rgb,Stand4);
        float phase=frac(W.y)*6.283185;
        float angle=floor(W.y)*.001;
        float j=phase+Seconds*(2.3+.3*phase);
        float sway=sin(j)*2.3+cos(j*.41+phase);
        float lift=max(0.,sin(phase*2.+Seconds*6.));
        float cheer=saturate(reaction.r*1.5-.42*abs(sin(phase)));
        float boo=saturate(reaction.g*1.6-.55*lift);
        float toss=reaction.b*(.75+.25*cos(phase));
        float rise=reaction.a*smoothstep(0.,1.,Seating.y)*(.9+.1*sin(phase));
        float amp=abs(W.x);
        float hand=max(0.,amp-1.);
        float2 outwards=float2(cos(angle),sin(angle));
        float2 lateral=float2(-outwards.y,outwards.x);
        float2 delta=lateral*(sway*amp-sign(W.x)*hand*(8.*lift+9.*cheer));
        delta-=outwards*((4.+8.*boo)*hand*sin(j+phase)+amp*boo*4.);
        float z=amp*(1.6*sin(j*.78)+5.*cheer*lift)+hand*(5.*sin(j)+cheer*(19.+12.*lift)-boo*14.);
        float throwingHand=hand*step(0.,W.x);
        delta-=outwards*(throwingHand*toss*25.+rise*4.);
        z+=toss*throwingHand*19.+rise*14.;
        return float3(delta,z);
        """,pins,unreal.CustomMaterialOutputType.CMOT_FLOAT3,mp.MP_WORLD_POSITION_OFFSET,0)
    calc(mat,"return lerp(Cloth, Portrait, step(.001, Coords.x));",
         {'Cloth':(dye,''),'Portrait':(face,'RGB'),'Coords':(uv,'')},
         unreal.CustomMaterialOutputType.CMOT_FLOAT3,mp.MP_BASE_COLOR,310)
    assert assets.save_loaded_asset(mat,False)

for original,key in [('M_ActorFilmN10063Skin','SkinShade'),('M_ActorWeave','ClothShade')]:
    dest=folder+'/M_'+key
    if assets.does_asset_exist(dest):
        continue
    template=assets.load_asset('/Game/Headland/Surfaces/'+original)
    main=lib.get_material_property_input_node(template,mp.MP_BASE_COLOR)
    if not main:
        unreal.log_warning('No base colour in '+original)
        continue
    mat=assets.duplicate_asset('/Game/Headland/Surfaces/'+original,dest)
    existing=lib.get_material_property_input_node(mat,mp.MP_BASE_COLOR)
    colour=expression(mat,unreal.MaterialExpressionVectorParameter,-560,-780,
                      parameter_name='Variation',default_value=unreal.LinearColor(1,1,1,1))
    multiply=expression(mat,unreal.MaterialExpressionMultiply,-220,-670)
    assert lib.connect_material_expressions(existing,'',multiply,'A')
    assert lib.connect_material_expressions(colour,'',multiply,'B')
    assert lib.connect_material_property(multiply,'',mp.MP_BASE_COLOR)
    assert assets.save_loaded_asset(mat,False)
