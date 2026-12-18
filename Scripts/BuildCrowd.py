"""Author instanced animation, wardrobe and the audience portrait atlas for UE."""
from pathlib import Path
import unreal

project=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
exec((project/'Content/Python/init_unreal.py').read_text(encoding='utf-8-sig'))
ct=unreal.CustomMaterialOutputType
def portrait(name):
    path=project/f'ArtSource/{name}.png'
    if not assets.does_asset_exist(folder+'/'+name):
        task=unreal.AssetImportTask()
        for k,v in dict(filename=str(path),destination_path=folder,automated=True,save=True).items():
            task.set_editor_property(k,v)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    atlas=assets.load_asset(folder+'/'+name)
    assert atlas
    return atlas

atlas,patrons=portrait('Spectators'),portrait('Patrons')
linen=assets.load_asset(folder+'/Surfaces/T_Linen_D')
assert atlas and linen
mat=master('M_Audience')
if mat is None:
    mat=assets.load_asset(folder+'/M_Audience')
    lib.delete_all_material_expressions(mat)
mat.set_editor_property('used_with_instanced_static_meshes',True)
mat.set_editor_property('two_sided',True)


locks={}
dest=folder+'/CrowdHair'
assets.make_directory(dest)
for path in sorted((project/'ArtSource/CrowdHair').glob('*.png')):
    name=path.stem
    if not assets.does_asset_exist(dest+'/'+name):
        task=unreal.AssetImportTask()
        for key,value in dict(filename=str(path),destination_path=dest,automated=True,save=True).items():
            task.set_editor_property(key,value)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    asset=assets.load_asset(dest+'/'+name)
    assert asset
    asset.set_editor_property('max_texture_size',2048)
    assets.save_loaded_asset(asset,False)
    locks[name]=asset
assert len(locks)>=9
mat.set_editor_property('blend_mode',unreal.BlendMode.BLEND_MASKED)
mat.set_editor_property('opacity_mask_clip_value',.347)
mat.set_editor_property('tangent_space_normal',False)

def scalar(key,y,default=0.):
    return expression(mat,unreal.MaterialExpressionScalarParameter,-1670,y,parameter_name=key,default_value=default)


def interp(value,x,y):
    node=expression(mat,unreal.MaterialExpressionVertexInterpolator,x,y)
    assert lib.connect_material_expressions(value,'',node,'')
    return node


# Use a direct vertex index, not a normalized UV. 0..1023 is exact in FP16.
idnode=expression(mat,unreal.MaterialExpressionTextureCoordinate,-1460,-540,coordinate_index=1)
seed=expression(mat,unreal.MaterialExpressionPerInstanceRandom,-1680,550)
rank=expression(mat,unreal.MaterialExpressionPerInstanceCustomData,-1680,780,data_index=0)
pattern=expression(mat,unreal.MaterialExpressionTextureObjectParameter,-1730,-1130,
                   texture=linen,parameter_name='Offsets')
applause=expression(mat,unreal.MaterialExpressionTextureObjectParameter,-2000,-1120,
                     texture=linen,parameter_name='Applause')
vars={'IndexUV':(idnode,''),'Applause':(applause,''),'Offsets':(pattern,''),'Seed':(seed,''),'Bank':(rank,'')}
for index,key in enumerate(('BaseXY','RootInfo','NeckInfo'),5):
    vars[key]=(expression(mat,unreal.MaterialExpressionTextureCoordinate,-1680,-400+160*(index-5),
                          coordinate_index=index),'')
seat=[]
for index in range(1,5):
    seat.append(expression(mat,unreal.MaterialExpressionPerInstanceCustomData,-1960,450+index*150,
                           data_index=index))
vars['SeatColumn']=(seat[0],'')
vars['SeatRow']=(seat[1],'')
vars['Sightlines']=(expression(mat,unreal.MaterialExpressionTextureObjectParameter,-1930,-1300,
                    texture=linen,parameter_name='Sightlines'),'')
for i,k in enumerate(['Rows','Seconds','Clips','Clap']):
    vars[k]=(scalar(k,-1810+i*140,1. if i==0 else 0.),'')
args=[]
for name in vars:
    pin=unreal.CustomInput()
    pin.set_editor_property('input_name',name)
    args.append(pin)
samples='''
    int2 seatXY=int2(2*int(SeatColumn+.5),int(SeatRow+.5));
    float4 prev=Sightlines.Load(int3(seatXY,0));
    float4 nextLook=Sightlines.Load(int3(seatXY+int2(1,0),0));
    float3 sight=lerp(prev.xyz,nextLook.xyz,saturate((Seconds-nextLook.w)*15.));
    int cell=(int)(Bank+.5);
    int tier=cell%5;
    float4 wave=Applause.Load(int3(cell/5,tier,0));
    float crowd=frac(Seed*27.91+.17);
    float hurdle=.025+.32*crowd+.017*(4.-tier);
    float joy=smoothstep(hurdle,hurdle+.32,wave.r*1.45);
    float jeer=smoothstep(hurdle,hurdle+.27,wave.g*1.6);
    float shock=smoothstep(.04+.15*crowd,.42+.15*crowd,wave.a*1.6);
    float thrower=(tier==0 && frac(Seed*5.79)<.31) ? smoothstep(.024,.35,wave.b) : 0.;
    float react=max(max(joy,jeer),max(thrower,shock));
    float stepRate=.32+Seed*.16;
    float loop=Seconds*stepRate+Seed*5.38;
    float f=frac(loop)*24.;
    int i=min(23,(int)floor(f));
    int j=(i+1)%24;
    int h=max(1,(int)Rows);
    int v=(Seed<.093+.024*tier)?72:0;
    int w=jeer>joy?48:24;
    if(shock>max(joy,jeer) && wave.a>wave.r+.1)w=72;
    if(Clips>=6.){
        if(joy>=jeer && crowd>.7 && v==0)w=96;
        if(thrower>.02)w=120;
    }
    float fast=step(.5,Clap);
    float rate=.47+.29*Seed;
    if(w==96 || (w==24 && fast>.5))rate=.89+.33*Seed;
    float act=frac(Seconds*rate+Seed*3.86)*24.;
    if(w==120)act=clamp(wave.b*14.,0.,14.);
    int k=min(23,(int)floor(act));
    int l=(k+1)%24;
    int2 texel=int2(IndexUV+.5);
    float4 x=Offsets.Load(int3(texel.x,texel.y+(i+v)*h,0));
    float4 y=Offsets.Load(int3(texel.x,texel.y+(j+v)*h,0));
    float4 u=Offsets.Load(int3(texel.x,texel.y+(k+w)*h,0));
    float4 z=Offsets.Load(int3(texel.x,texel.y+(l+w)*h,0));
    // The pivots travel with the spine through seated, standing, angry
    // and throwing poses. Every vertex in the instance shares their cache.
    int4 framePage=(int4(i+v,j+v,k+w,l+w)+1)*h-1;
    float4 baseA=lerp(Offsets.Load(int3(1022,framePage.x,0)),Offsets.Load(int3(1022,framePage.y,0)),frac(f));
    float4 baseB=lerp(Offsets.Load(int3(1022,framePage.z,0)),Offsets.Load(int3(1022,framePage.w,0)),frac(act));
    float4 hip=lerp(baseA,baseB,react);
    float4 neckA=lerp(Offsets.Load(int3(1023,framePage.x,0)),Offsets.Load(int3(1023,framePage.y,0)),frac(f));
    float4 neckB=lerp(Offsets.Load(int3(1023,framePage.z,0)),Offsets.Load(int3(1023,framePage.w,0)),frac(act));
    float4 neck=lerp(neckA,neckB,react);
    float3 angle=float3(sight.x*RootInfo.y,(sight.y-.63*hip.w)*NeckInfo.x,
                        (sight.z-.81*neck.w)*NeckInfo.x);
    float3 sn,cs;
    sincos(angle,sn,cs);
'''
motion=expression(mat,unreal.MaterialExpressionCustom,-900,-740,inputs=args,
    output_type=ct.CMOT_FLOAT3,code=samples + '''
    float3 base=float3(BaseXY,RootInfo.x);
    float3 p=base+lerp(lerp(x,y,frac(f)),lerp(u,z,frac(act)),react).xyz;
    float lid=frac(Seconds*(.19+.155*Seed)+Seed*12.76);
    float blink=1.-smoothstep(.002,.024,abs(lid-.5));
    p.z-=blink*.68*NeckInfo.y;
    p-=neck.xyz;
    p.xz=float2(cs.z*p.x-sn.z*p.z, sn.z*p.x+cs.z*p.z);
    p.xy=float2(cs.y*p.x-sn.y*p.y, sn.y*p.x+cs.y*p.y);
    p+=neck.xyz-hip.xyz;
    p.xy=float2(cs.x*p.x-sn.x*p.y, sn.x*p.x+cs.x*p.y);
    return p+hip.xyz-base;
''')
for name,(value,key) in vars.items():
    assert lib.connect_material_expressions(value,key,motion,name)
orient=expression(mat,unreal.MaterialExpressionTransform,-490,-690,
    transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_INSTANCE,
    transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
assert lib.connect_material_expressions(motion,'',orient,'')
assert lib.connect_material_property(orient,'',mp.MP_WORLD_POSITION_OFFSET)
shading=expression(mat,unreal.MaterialExpressionCustom,-940,-1370,inputs=args,
    output_type=ct.CMOT_FLOAT3,code=samples + '''
    float4 data=float4(x.w,y.w,u.w,z.w);
    float3 n[4];
    [unroll] for(int slot=0;slot<4;++slot){
        float b=floor(data[slot]/64.);
        float2 oct=float2(data[slot]-64.*b,b)/float2(63.,31.)*2.-1.;
        float3 dir=float3(oct,1.-abs(oct.x)-abs(oct.y));
        if(dir.z<0.)dir.xy=(1.-abs(dir.yx))*sign(dir.xy);
        n[slot]=normalize(dir);
    }
    float3 v1=lerp(n[0],n[1],frac(f));
    float3 v2=lerp(n[2],n[3],frac(act));
    float3 p=lerp(v1,v2,react);
    p.xz=float2(cs.z*p.x-sn.z*p.z, sn.z*p.x+cs.z*p.z);
    p.xy=float2(cs.y*p.x-sn.y*p.y, sn.y*p.x+cs.y*p.y);
    p.xy=float2(cs.x*p.x-sn.x*p.y, sn.x*p.x+cs.x*p.y);
    return normalize(p+float3(.00001,0.,0.));
''')
for name,(value,key) in vars.items():
    assert lib.connect_material_expressions(value,key,shading,name)
world=expression(mat,unreal.MaterialExpressionTransform,-500,-1390,
    transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_INSTANCE,
    transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
assert lib.connect_material_expressions(shading,'',world,'')
normal=interp(world,-310,-1320)

# The near and far meshes share a single palette schema. Two half-precision
# UV pairs keep linear data unchanged in the runtime static mesh builder.
rg=expression(mat,unreal.MaterialExpressionTextureCoordinate,-1370,100,coordinate_index=3)
ba=expression(mat,unreal.MaterialExpressionTextureCoordinate,-1370,190,coordinate_index=4)
uv=expression(mat,unreal.MaterialExpressionTextureCoordinate,-1430,320)
cloth=expression(mat,unreal.MaterialExpressionTextureCoordinate,-1440,510,coordinate_index=2)
tile=expression(mat,unreal.MaterialExpressionFrac,-1180,320)
assert lib.connect_material_expressions(uv,'',tile,'')
face=expression(mat,unreal.MaterialExpressionTextureSample,-870,230,texture=atlas)
second=expression(mat,unreal.MaterialExpressionTextureSample,-870,440,texture=patrons)
weave=expression(mat,unreal.MaterialExpressionTextureSample,-890,650,texture=linen)
assert lib.connect_material_expressions(tile,'',face,'UVs')
assert lib.connect_material_expressions(tile,'',second,'UVs')
assert lib.connect_material_expressions(cloth,'',weave,'UVs')
hair=expression(mat,unreal.MaterialExpressionTextureSampleParameter2D,-870,920,
                parameter_name='Scalp',texture=locks['short01'])
assert lib.connect_material_expressions(uv,'',hair,'UVs')
# The vertex animation rotates the surface at each frame. Recover the
# deformed tangent basis from UV and position differentials in the pixel
# shader so the weave follows a folding tunic and the scalp keeps its grain.
surface=expression(mat,unreal.MaterialExpressionWorldPosition,-1910,1610)
bump=expression(mat,unreal.MaterialExpressionTextureSample,-850,1630,
    texture=assets.load_asset(folder+'/Surfaces/T_Linen_N'),
    sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
masks=expression(mat,unreal.MaterialExpressionTextureSample,-860,1870,
    texture=assets.load_asset(folder+'/Surfaces/T_Linen_ARM'),
    sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
for sample in (bump,masks):assert lib.connect_material_expressions(cloth,'',sample,'UVs')
calc(mat,'''
    float id=Tag.y*255.;
    float3 n=WorldN*rsqrt(max(.00001,dot(WorldN,WorldN)));
    float3 ux=ddx(Site),uy=ddy(Site);
    float2 dx=ddx(UV),dy=ddy(UV);
    float3 u=cross(uy,n),v=cross(n,ux);
    float3 tx=u*dx.x+v*dy.x;
    float3 ty=u*dx.y+v*dy.y;
    float inv=rsqrt(max(max(dot(tx,tx),dot(ty,ty)),.0000001));
    float3 linen=(tx*Bump.x+ty*Bump.y)*inv*.82;
    float height=log2(.038+dot(Strands,float3(.38,.5,.12)));
    float3 locks=(u*ddx(height)+v*ddy(height))*.17;
    locks*=min(1.,.46*rsqrt(max(.00001,dot(locks,locks))));
    float3 detail=id<48.?linen:abs(id-96.)<2.?locks:0.;
    return normalize(n+detail+float3(0.,0.,.00001));
''',{'Tag':(ba,''),'WorldN':(normal,''),'Site':(surface,''),'UV':(cloth,''),
     'Bump':(bump,'RGB'),'Strands':(hair,'RGB')},ct.CMOT_FLOAT3,mp.MP_NORMAL,1550)
calc(mat,'return abs(Tag.y*255.-96.)<2.?Coverage:1.;',
     {'Tag':(ba,''),'Coverage':(hair,'A')},ct.CMOT_FLOAT1,mp.MP_OPACITY_MASK,1150)
wet=scalar('Wetness',1120)
pins={'RedGreen':(rg,''),'BlueID':(ba,''),'Face':(face,'RGB'),'Patron':(second,'RGB'),'Strands':(hair,'RGB'),
      'UV':(uv,''),'Weave':(weave,'RGB'),
      'Seed':(interp(seed,-1070,910),''),'Bank':(interp(rank,-1060,1130),''),'Wet':(wet,'')}
import re
palette=(project/'Source/BBAEBIUS/AudienceWardrobe.h').read_text()
swatches=re.findall(r'0x([0-9a-f]{6})\b',palette.split('hues[]')[1].split('};')[0])
assert len(swatches)==11
pigments=','.join('float3('+','.join(f'{(b/255)**2.2:.6f}' for b in bytes.fromhex(c))+')' for c in swatches)
pins['Palette']=(interp(seat[2],-1180,1250),'')
pins['Finish']=(interp(seat[3],-1180,1330),'')
pins['Clock']=vars['Seconds']
for index in ('A','B'):
    eye=expression(mat,unreal.MaterialExpressionVectorParameter,-1440,1640+180*(index=='B'),
                   parameter_name='Lid'+index,default_value=unreal.LinearColor(.1,.2,.02,.01))
    pins['Size'+index]=(eye,'')
    pins['Depth'+index]=(eye,'A')
calc(mat,'''float3 swatches[11]={'''+pigments+'''};
    float kind=BlueID.y*255.;
    float3 dye=float3(RedGreen,BlueID.x);
    float pale=frac(Seed*6.178);
    float tier=fmod(floor(Bank+.5),5.);
    float3 face=lerp(Face,Patron,step(1.,UV.x));
    float random=frac(Seed*59.449);
    float3 toga=lerp(float3(.53,.387,.241),float3(.69,.604,.45),pale);
    float3 tunic=lerp(float3(.045,.083,.10),float3(.28,.031,.021),smoothstep(.25,.37,random));
    tunic=lerp(tunic,float3(.25,.126,.044),smoothstep(.48,.55,random));
    tunic=lerp(tunic,float3(.07,.142,.105),smoothstep(.62,.68,random));
    tunic=lerp(tunic,toga,smoothstep(.77,.93,random));
    float noble=(1.-smoothstep(.02,1.72,tier));
    tunic=lerp(tunic,toga,noble*smoothstep(.13,.54,frac(Seed*10.15)));
    int dyeId=int(Palette+.5);
    int finishId=int(Finish+.5);
    float value=.73+.033*float((finishId>>3)&15);
    float3 cloth=swatches[min(dyeId&15,10)]*value;
    float3 accent=swatches[min(dyeId>>4,10)];
    tunic=lerp(tunic,cloth,.72);
    tunic=lerp(tunic,toga,noble*smoothstep(.43,.72,frac(Seed*18.5))*.91);
    float3 color=dye;
    if(kind<16.)color=lerp(dye,tunic,.76)*(.54+.54*dot(dye,float3(.56,.66,.24)));
    if(kind>16.&&kind<48.){
        float amount=(finishId>>7)>0?.57:.19;
        color=lerp(color,accent*(.55+dot(dye,float3(.31,.62,.17))),amount);
        color*=.9+.026*float(finishId&7);
    }
    if(kind<48.)color*=lerp(float3(.67,.74,.84),float3(1.17,1.,.85),pale)*(.44+Weave*1.63);
    if(abs(kind-88.)<2.)color*=.7+Weave.r*.97;
    if(abs(kind-96.)<2.){
        float melanin=dot(Strands,float3(.36,.52,.12));
        float variance=.76+.43*frac(3.96*Seed);
        color=variance*(dye*(.33+min(7.,melanin*9.7))+Strands*.094);
    }
    if(kind>=127. && kind<254.75)
        color=lerp(dye,face,saturate((kind-128.)/126.))*(.84+.26*pale);
    if(kind>165.){
        float blink=1.-smoothstep(.002,.024,abs(frac(Clock*(.19+.155*Seed)+Seed*12.76)-.5));
        float2 xy=frac(UV);
        float2 a=(xy-SizeA.xy)/max(.001,float2(SizeA.z,DepthA));
        float2 b=(xy-SizeB.xy)/max(.001,float2(SizeB.z,DepthB));
        float2 at=dot(a,a)<dot(b,b)?a:b;
        float lower=.63-.4*at.x*at.x;
        float mask=(1.-smoothstep(.77,1.31,length(at*float2(.97,.79))))*blink;
        float lid=.49+.28*smoothstep(.05,.32,abs(at.y-lower));
        color=lerp(color,dye*lid,mask);
    }
    return color*(.86+.27*Seed)*(1.-Wet*(kind<50.?.39:.17));
''',pins,ct.CMOT_FLOAT3,mp.MP_BASE_COLOR,130)
calc(mat,'''
    float id=Tag.y*255.;
    if(id<48.)return .59+.36*Packed.g-.24*Wet;
    if(id<80.)return .66-.27*Wet;
    if(id<104.)return .67-.25*Wet-.19*Strands.g;
    if(id<121.)return .34-.12*Wet;
    return .62-.17*Wet;
''',{'Wet':(wet,''),'Tag':(ba,''),'Packed':(masks,'RGB'),'Strands':(hair,'RGB')},
     ct.CMOT_FLOAT1,mp.MP_ROUGHNESS,800)
calc(mat,'float k=Tag.y*255.;return k<48.?.18:k<80.?.31:k<104.?.38:k<121.?.52:.34;',
     {'Tag':(ba,'')},ct.CMOT_FLOAT1,mp.MP_SPECULAR,1840)
calc(mat,'return Tag.y*255.<48.?Packed.r:1.;',{'Tag':(ba,''),'Packed':(masks,'RGB')},
     ct.CMOT_FLOAT1,mp.MP_AMBIENT_OCCLUSION,2050)
calc(mat,'return (abs(Tag.y*255.-112.)<7.)?.71:0.;',
     {'Tag':(ba,'')},ct.CMOT_FLOAT1,mp.MP_METALLIC,1040)
assert assets.save_loaded_asset(mat,False)
unreal.log('AUDIENCE MATERIAL READY')
