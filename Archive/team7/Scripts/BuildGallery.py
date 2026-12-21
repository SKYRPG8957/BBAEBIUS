"""Bake GPU crowd motion and non-destructive actor colour variants."""
import unreal
from pathlib import Path
project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
exec((project/'Content/Python/init_unreal.py').read_text(encoding='utf-8-sig'))
mat = master('M_Gallery')
if mat:
    coord = expression(mat, unreal.MaterialExpressionTextureCoordinate, -1220, -220)
    uv = expression(mat, unreal.MaterialExpressionTextureCoordinate, -1220, 610, coordinate_index=1)
    dye = expression(mat, unreal.MaterialExpressionVertexColor, -1020, 380)
    face = expression(mat, unreal.MaterialExpressionTextureSample, -830, 610, texture=assets.load_asset(folder+'/Faces'))
    assert lib.connect_material_expressions(uv, '', face, 'UVs')
    pins = {'W':(coord,'')}
    for i,k in enumerate(['Seconds','Cheering','Jeering']):
        pins[k]=(expression(mat,unreal.MaterialExpressionScalarParameter,-920,-440-130*i,
                            parameter_name=k, default_value=0.),'')
    calc(mat, """
        float phase=frac(W.y)*6.283185;
        float angle=floor(W.y)*.001;
        float j=phase+Seconds*(2.3+.3*phase);
        float sway=sin(j)*2.3+cos(j*.41+phase);
        float lift=max(0.,sin(phase*2.+Seconds*6.));
        float cheer=saturate(Cheering*1.5-.42*abs(sin(phase)));
        float boo=saturate(Jeering*1.6-.55*lift);
        float amp=abs(W.x);
        float hand=max(0.,amp-1.);
        float2 outwards=float2(cos(angle),sin(angle));
        float2 lateral=float2(-outwards.y,outwards.x);
        float2 delta=lateral*(sway*amp-sign(W.x)*hand*(8.*lift+9.*cheer));
        delta-=outwards*((4.+8.*boo)*hand*sin(j+phase)+amp*boo*4.);
        float z=amp*(1.6*sin(j*.78)+5.*cheer*lift)+hand*(5.*sin(j)+cheer*(19.+12.*lift)-boo*14.);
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
