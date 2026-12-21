"""Hammered iron, copper trim, hide and the articulated sword arm for UE 5.9."""
import unreal
from pathlib import Path

project=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
exec((project/'Content/Python/init_unreal.py').read_text(encoding='utf-8-sig'))
ct=unreal.CustomMaterialOutputType


def sleeve(mat):
    # Straight, elbow-centred section in centimetres. Both halves share
    # a miter halfway between their axes. A turn of the wrist fades to
    # zero by the time it reaches the elbow.
    args={}
    for i,key in enumerate(('Plane','Depth'),1):
        args[key]=expression(mat,unreal.MaterialExpressionTextureCoordinate,-1640,-1340+i*175,
                             coordinate_index=i)
    for i,key in enumerate(('HalfAngle','Wrist','Length')):
        args[key]=expression(mat,unreal.MaterialExpressionScalarParameter,-1690,-1760+i*178,
                             parameter_name=key,default_value=31. if i==2 else 0.)
    pins=[]
    for key in args:
        pin=unreal.CustomInput()
        pin.set_editor_property('input_name',key)
        pins.append(pin)
    move=expression(mat,unreal.MaterialExpressionCustom,-940,-1030,inputs=pins,
        output_type=ct.CMOT_FLOAT3,code='''
        float3 p=float3(Plane.xy,Depth.x);
        float s=abs(p.z);
        float t=saturate(s/max(1.,Length));
        float side=Depth.y;
        float turn=side>0.?Wrist*t*t:0.;
        float sn,cs;
        sincos(turn,sn,cs);
        float x=cs*p.x-sn*p.y,y=sn*p.x+cs*p.y;
        float2 arc=float2(cos(HalfAngle),-side*sin(HalfAngle));
        float2 direction=normalize(lerp(arc,float2(1.,0.),saturate(s/2.6)));
        float slide=max(0.,-x)*tan(HalfAngle)*(1.-t);
        float3 bent=float3(x,y,p.z+side*slide);
        if(x>0.)bent.xz=float2(0.,p.z)+direction*x;
        return bent-p;
        ''')
    for key,node in args.items():assert lib.connect_material_expressions(node,'',move,key)
    world=expression(mat,unreal.MaterialExpressionTransform,-550,-990,
        transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,
        transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    assert lib.connect_material_expressions(move,'',world,'')
    assert lib.connect_material_property(world,'',mp.MP_WORLD_POSITION_OFFSET)


def forge(key,flex):
    mat=master(key)
    if mat is None:
        mat=assets.load_asset(folder+'/'+key)
        lib.delete_all_material_expressions(mat)
    mat.set_editor_property('two_sided',True)
    if flex:sleeve(mat)
    color=expression(mat,unreal.MaterialExpressionVertexColor,-1320,-150)
    wet=expression(mat,unreal.MaterialExpressionScalarParameter,-1320,150,
                   parameter_name='Wetness',default_value=0.)
    uv=expression(mat,unreal.MaterialExpressionTextureCoordinate,-1370,460)
    def sample(name,kind,y):
        texture=assets.load_asset('/Game/Headland/Sources/T_rusty_metal_03_'+name)
        assert texture
        return expression(mat,unreal.MaterialExpressionTextureSample,-929,y,texture=texture,sampler_type=kind)
    oxide=sample('D_59302a',unreal.MaterialSamplerType.SAMPLERTYPE_COLOR,0)
    dent=sample('N_66f584',unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL,410)
    keys={'Pigment':(color,''),'Metal':(color,'A'),'Wet':(wet,''),'Oxide':(oxide,'RGB'),'UV':(uv,'')}
    detail='''
        float2 grain=UV*float2(86.,156.);
        float hash=frac(52.982*frac(dot(floor(grain),float2(.06711,.005837))));
        float pit=smoothstep(.18,.63,Oxide.r+.13*hash-.2*Oxide.g);
        float bright=smoothstep(.019,.24,Oxide.g);
        float alloy=smoothstep(.28,.72,Metal);
        float hairline=pow(abs(sin(UV.y*913.+Oxide.g*27.+.29*sin(52.*UV.x))),42.);
        float scratch=hairline*smoothstep(.14,.45,Oxide.r);
    '''
    calc(mat,detail+'''
        float3 hide=Pigment*(.74+.42*bright+.08*hash)*lerp(1.,.63,Wet);
        float3 plate=Pigment*(.81+.39*bright+.16*scratch+.026*hash);
        plate=lerp(plate,Oxide*float3(.75,.58,.39),.22*pit);
        return lerp(hide,plate,alloy);
    ''',keys,ct.CMOT_FLOAT3,mp.MP_BASE_COLOR,-410)
    calc(mat,detail+'''
        float micro=lerp(.65,.26,alloy)+.23*pit+.095*(1.-bright)-.09*scratch;
        return clamp(micro*(1.-Wet*(.34+.18*bright)),.105,.87);
    ''',keys,ct.CMOT_FLOAT1,mp.MP_ROUGHNESS,-88)
    calc(mat,detail+'''
        return Metal*(1.-.31*pit);
    ''',keys,ct.CMOT_FLOAT1,mp.MP_METALLIC,208)
    calc(mat,detail+'''
        float2 q=frac(grain*.37)-.5;
        float droplet=max(0.,1.-dot(q,q)*13.9)*step(.64,hash);
        float2 relief=Bump.xy*lerp(.39,.235,alloy)+q*(Wet*droplet*.86);
        return normalize(float3(relief,1.));
    ''',{**keys,'Bump':(dent,'RGB')},ct.CMOT_FLOAT3,mp.MP_NORMAL,520)
    assert assets.save_loaded_asset(mat,False)


forge('M_Burnished',False)
forge('M_Manica',True)
unreal.log('ARMORY MATERIAL READY')
