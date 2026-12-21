"""Weathered bronze, cloth, bay coat and mane for the CC BY War Horse rig."""
import unreal
from pathlib import Path

project=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
exec((project/'Content/Python/init_unreal.py').read_text(encoding='utf-8-sig'))
horse=folder+'/Warhorse/Warhorse/Textures/'
ct=unreal.CustomMaterialOutputType
st=unreal.MaterialSamplerType
for key,source,rough,metal,tone in [
        ('Bay','fur',.57,.0,'float3(.235,.073,.028)'),
        ('Mane','hair',.46,.0,'float3(.042,.023,.016)'),
        ('Harness','hide',.55,.03,'float3(.086,.038,.019)'),
        ('Stirrup','plate',.39,.77,'float3(.27,.23,.19)'),
        ('Barding','plate',.37,.82,'float3(.275,.226,.177)'),
        ('Edge','plate',.33,.85,'float3(.66,.40,.16)'),
        ('Saddlecloth','web',.78,.0,'float3(.17,.025,.014)')]:
    mat=master('M_Wet'+key)
    if mat is None:
        mat=assets.load_asset(folder+'/M_Wet'+key)
        lib.delete_all_material_expressions(mat)
    mat.set_editor_property('used_with_skeletal_mesh',True)
    def sample(path,kind,y):
        tex=assets.load_asset(path)
        assert tex,path
        return expression(mat,unreal.MaterialExpressionTextureSample,-890,y,texture=tex,sampler_type=kind)
    tint=sample(horse+source,st.SAMPLERTYPE_COLOR,0)
    bumps=sample(horse+source+'_normal',st.SAMPLERTYPE_NORMAL,340)
    uv=expression(mat,unreal.MaterialExpressionTextureCoordinate,-1200,0)
    bind=expression(mat,unreal.MaterialExpressionPreSkinnedPosition,-1380,820)
    stable=expression(mat,unreal.MaterialExpressionVertexInterpolator,-1050,820)
    assert lib.connect_material_expressions(bind,'',stable,'')
    wet=expression(mat,unreal.MaterialExpressionScalarParameter,-1140,-245,parameter_name='Wetness',default_value=0.)
    inputs={'D':(tint,'RGB'),'N':(bumps,'RGB'),'Wet':(wet,''),'UV':(uv,''),'P':(stable,'')}
    head='''
        float2 q=P.xy+P.zz*float2(.34,.78);
        float veins=sin(q.x*.164+sin(q.y*.34)+.98*sin(q.y*.17))*sin(q.y*.238);
        float fleck=sin(q.y*.66+sin(q.x*.36))*sin(q.x*.311+.73*sin(q.y*.89));
        float spots=lerp(veins,fleck,.36);
        float damp=saturate(Wet*(1.05+spots*.26+N.y*.21));
        float3 base=D*'''+tone+';'
    special=''
    if key=='Bay':
        special='''
            float stocking=1.-smoothstep(39.,75.,P.z+spots*6.);
            float ridge=smoothstep(89.,177.,P.z)*.36;
            float fade=.74+.29*saturate(.38+N.g)+.11*spots+.063*fleck;
            base=lerp(base,float3(.038,.022,.016)*D,stocking*.89);
            base*=fade*(1.-ridge);
            base*=float3(1.+.08*veins,.96+.09*spots,.93+.06*veins);
        '''
    elif key=='Saddlecloth':
        special='''
            float hem=min(abs(frac(UV.x)-.5),abs(frac(UV.y)-.5));
            float border=abs(frac(UV.y*4)-.5);
            float diamond=abs(frac((UV.x*1.37+UV.y)*21)-.5)+abs(frac((UV.x*1.37-UV.y)*21)-.5);
            float thread=1.-smoothstep(.035,.073,border);
            float edge=1.-smoothstep(.002,.006,abs(hem-.445));
            float brocade=saturate(.12+.07*veins)*smoothstep(.69,.87,diamond);
            base=lerp(base,D*float3(.61,.39,.16),saturate(thread*.78+edge+brocade));
            base*=.94+.16*spots+.04*sin(UV.x*1260.);
        '''
    elif key in ('Barding','Edge','Stirrup'):
        special='''
            float oxidation=smoothstep(.41,.77,.46*spots+.36*veins+.32*(1.-D.g));
            base=lerp(base*.89,float3(.083,.079,.046),oxidation);
            base*=.83+.18*D.r+.21*spots;
        '''
    calc(mat,head+special+'return base*(1.-.47*damp);',inputs,ct.CMOT_FLOAT3,mp.MP_BASE_COLOR,0)
    calc(mat,head+'return lerp(saturate('+str(rough)+'+.087*spots+.13*N.x),.125+.071*fleck+.084*abs(N.y),damp);',
         inputs,ct.CMOT_FLOAT1,mp.MP_ROUGHNESS,360)
    calc(mat,head+'''
        float2 seed=UV*float2(158.,197.);
        float2 xy=frac(seed)-.5;
        float bead=(1.-smoothstep(.04,.128,length(xy)))*Wet;
        float groove=sin(UV.y*2548.+sin(59.*UV.x)*11.)*.045*(1.+damp);
        return normalize(float3(N.xy*(.86-.23*damp)+xy*bead*4.+float2(groove,0),max(.45,N.z)));
    ''',inputs,ct.CMOT_FLOAT3,mp.MP_NORMAL,680)
    value=expression(mat,unreal.MaterialExpressionConstant,-500,1080,r=metal)
    assert lib.connect_material_property(value,'',mp.MP_METALLIC)
    if key in ('Stirrup','Harness'):
        adjust=expression(mat,unreal.MaterialExpressionScalarParameter,-1220,1370,parameter_name='Shortening',default_value=0.)
        motion={'Amount':(adjust,'')}
        wpo='return float3(0,0,Amount);'
        if key=='Harness':
            # The measured strap UV islands sit above v=.998. Do not shorten
            # the belly girth that crosses the same region in bind space.
            motion.update({'BindPos':(bind,''),'MapCoord':(uv,'')})
            wpo="""
                float strap=step(35.6,abs(BindPos.x))*step(abs(BindPos.y),5.01)
                            *step(MapCoord.x,.125)*step(.99,MapCoord.y);
                return float3(0,0,Amount*strap*saturate((129.-BindPos.z)/29.5));
            """
        calc(mat,wpo,motion,ct.CMOT_FLOAT3,mp.MP_WORLD_POSITION_OFFSET,1240)
    assets.save_loaded_asset(mat)
unreal.log('STABLE MATERIALS READY')

