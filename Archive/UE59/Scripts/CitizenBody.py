"""Clothed Roman spectators from the CC0 MPFB game rig, in UE centimetres."""
from collections import defaultdict
from functools import lru_cache
from pathlib import Path
from io import StringIO
import json
import gzip
import struct
import zipfile

import numpy as np
from scipy.spatial import cKDTree

ROOT=Path(__file__).resolve().parents[1]
FIELD=ROOT/'Content/Field'
BONES=('Root','pelvis','spine_01','neck_01','head','clavicle_r','upperarm_r',
       'lowerarm_r','hand_r','thigh_r','calf_r','foot_r','clavicle_l','upperarm_l',
       'lowerarm_l','hand_l','thigh_l','calf_l','foot_l')
CLOTH,TRIM,LEATHER,HAIR,BRONZE,SKIN=0,32,64,96,112,128
# IDs correspond to the two original six-portrait contact sheets. Shape inputs
# interpolate authored adult morphs. They do not encode skill or game roles.
# hair, skin swatch, hair swatch, cloth, stripe, age, muscle, weight, morph
CAST=(
 ('short03',0xab6748,0x402e25,0xce9e66,0x732327,.46,.21,.35,.19),
 ('ponytail01',0xc48359,0x211b18,0x87323a,0xe6b573,.08,-.21,.14,.13),
 ('afro01',0x774632,0x251d18,0xe3dbc1,0x695b2a,.18,.6,-.22,.89),
 ('braid01',0xc08765,0xa69e97,0x394e54,0xb99256,.82,-.41,.58,.24),
 ('short02',0xcc885e,0x713821,0xad8e53,0x523728,.08,.67,-.36,.04),
 ('bob02',0xb47353,0x553827,0x6b6258,0xd69a36,.24,.05,-.22,.14),
 ('short04',0x975433,0x261d17,0x16474b,0xcaa05e,.27,.24,.56,.69),
 ('braid01',0xc18457,0x653722,0x6b2846,0xecba72,.45,-.12,.28,.08),
 ('short01',0xcf9471,0x97836e,0xa68e6d,0x822d1d,.71,.12,-.51,.02),
 ('ponytail01',0x75412f,0x251916,0xb76925,0x653225,.10,.22,-.18,.92),
 ('short03',0xb97c53,0x9d9085,0xe4d4b7,0x592f4a,.86,-.24,.47,.09),
 ('bob01',0xbc8057,0x472f22,0x995143,0xe4be8a,.06,.16,-.47,.12),
)


def unit(x):
    return x/np.maximum(1.e-9,np.linalg.norm(x,axis=-1,keepdims=True))


def tint(c):
    return np.array([c>>16,(c>>8)&255,c&255])/255.


def fade(a,b,x):
    u=np.clip((x-a)/(b-a),0,1)
    return u*u*(3-2*u)


def read_obj(text):
    faces=defaultdict(list)
    pts=[]
    name='body'
    for row in text.splitlines():
        if row.startswith('g '):name=row[2:].strip()
        if row.startswith('v '):pts.append([float(v) for v in row[2:].split()[:3]])
        if row.startswith('f '):
            q=[int(a.split('/')[0])-1 for a in row[2:].split()]
            # MPFB Y-up to UE Z-up changes the handedness of the winding.
            faces[name].extend((q[0],q[j],q[j-1]) for j in range(2,len(q)))
    return np.array(pts),{name:np.asarray(t,dtype='i4') for name,t in faces.items()}


def basis(p):
    return p[:,[2,0,1]]*np.array([10.,-10.,10.])


@lru_cache(maxsize=2)
def source(folder):
    p,parts=read_obj((folder/'base.obj').read_text())
    rig=json.loads((folder/'rig.game_engine.json').read_text())
    anchors=[np.unique(parts[rig[k]['head']['cube_name']]) for k in BONES]
    w=np.zeros((len(p),len(BONES)))
    for name,pairs in json.loads((folder/'weights.game_engine.json').read_text())['weights'].items():
        if name.startswith('spine_'):name='spine_01'
        if name.startswith('ball_'):name='foot_'+name[-1]
        if name not in BONES:name='hand_'+name[-1]
        if pairs:
            pairs=np.asarray(pairs)
            w[pairs[:,0].astype(int),BONES.index(name)]+=pairs[:,1]
    empty=w.sum(1)<1.e-6
    w[empty,1]=1.
    w/=w.sum(1,keepdims=True)
    return p,parts,anchors,w


@lru_cache(maxsize=48)
def target(folder,key):
    with gzip.open(folder/(key+'.target.gz'),'rt') as src:
        data='\n'.join(r for r in src if r.strip() and not r.startswith('#'))
    if not data:return np.empty((0,4))
    return np.loadtxt(StringIO(data),ndmin=2)


def fit(folder,person):
    _,_,_,_,_,age,muscle,mass,region=CAST[person]
    sex='female' if person%2 else 'male'
    p,parts,anchors,weights=source(folder)
    p=p.copy()
    for era,mix in [('old',age),('young',1.-age)]:
        def apply(key,weight):
            if weight>0:
                data=target(folder,key)
                p[data[:,0].astype(int)]+=data[:,1:]*weight*mix
        for style,weight in [('african',region),('caucasian',1-region)]:
            apply(f'{style}-{sex}-{era}',weight)
        def split(v):
            return [('average',1-abs(v)),('max' if v>0 else 'min',abs(v))]
        for tone,a in split(muscle):
            for size,b in split(mass):
                apply(f'universal-{sex}-{era}-{tone}muscle-{size}weight',a*b)
    q=basis(p)
    z0=q[parts['body'],2].min()
    q[:,2]-=z0
    joints=np.array([q[ids].mean(0) for ids in anchors])
    joints[0]=0
    return q,parts,joints,weights,p,z0


@lru_cache(maxsize=12)
def hair_definition(folder,name):
    with zipfile.ZipFile(folder/'makehuman_system_assets.zip')as z:
        base='hair/'+name+'/'
        descriptor=z.read(base+name+'.mhclo').decode('utf-8')
        assert 'CC0' in descriptor[:300]
        samples=[]
        scale={}
        obj=''
        reading=False
        for line in descriptor.splitlines():
            data=line.split()
            if not data or line.startswith('#'):continue
            if data[0].endswith('_scale'):
                scale[data[0][0]]=(int(data[1]),int(data[2]),float(data[3]))
            if data[0]=='obj_file':obj=data[1]
            if data[0]=='verts':
                reading=True
                continue
            if reading:
                if data[0]=='material':continue
                if not data[0].isdigit():break
                if len(data)==1:
                    samples.append([int(data[0])]*3+[1,0,0,0,0,0])
                else:
                    assert len(data)==9
                    samples.append(list(map(float,data)))
        vertices,faces=read_obj(z.read(base+obj).decode('utf-8'))
    assert len(samples)==len(vertices),(name,len(vertices),len(samples))
    return scale,np.asarray(samples),np.concatenate(list(faces.values()))


def fit_hair(folder,name,p,z0):
    scale,mapping,faces=hair_definition(folder,name)
    size=np.ones(3)
    for a,k in enumerate('xyz'):
        if k in scale:
            i,j,ref=scale[k]
            size[a]=abs(p[i,a]-p[j,a])/ref
    indices=mapping[:,:3].astype(int)
    raw=(p[indices]*mapping[:,3:6,None]).sum(1)+mapping[:,6:]*size
    points=basis(raw)
    points[:,2]-=z0
    return points,faces


@lru_cache(maxsize=1)
def portraits():
    result=[]
    for role in ('Spectators','Patrons'):
        with (FIELD/(role+'.bin')).open('rb') as src:
            for _ in range(6):
                n,t=struct.unpack('<II',src.read(8))
                result.append(np.fromfile(src,'<f4',n*5).reshape(n,5)[:478].astype('f8'))
                src.seek(t*12,1)
    return result


def normals(p,t):
    v=p[t]
    face=np.cross(v[:,1]-v[:,0],v[:,2]-v[:,0])
    n=np.zeros_like(p)
    for i in range(3):
        np.add.at(n,t[:,i],face)
    return unit(n)


def face_coords(q,parts,person):
    """Fit the atlas to each real head surface via eye, nose and jaw anchors."""
    landmarks=portraits()[person]
    left,right=(q[np.unique(parts['helper-'+side+'-eye'])].mean(0) for side in ('l','r'))
    center=(left+right)*.5
    head=q[np.unique(parts['body'])]
    region=head[(head[:,2]>center[2]-9)&(abs(head[:,1])<5)]
    tip=region[region[:,0].argmax()]
    jaw=region[(region[:,0]>center[0]+.43)&(region[:,2]<tip[2]-2)]
    chin=jaw[:,2].min() if len(jaw)>0 else center[2]-10
    # The model has eyelids, teeth, ears and the full back of the head.
    # Fade frontal projection before it reaches the ear or rear scalp.
    eye=landmarks[[468,473]].mean(0)
    width=np.linalg.norm(right-left)
    iw=np.linalg.norm(landmarks[468,1:3]-landmarks[473,1:3])
    sx=np.clip(iw/width,.85,1.32)
    sy=np.clip((eye[2]-landmarks[152,2])/max(9.,center[2]-chin),.9,1.38)
    scale=np.array([np.polyfit(landmarks[:,k],landmarks[:,k+2],1)[0] for k in (1,2)])
    yz=q[:,1:3]-center[1:]
    plane=yz*[sx,sy]
    # The cheeks taper gently to the temples. Maintain the eyelid line.
    plane[:,0]*=1.-.075*fade(3.,7.,abs(yz[:,0]))
    uv=eye[3:]+plane*scale
    tile=np.array([person%3,(person%6)//3])
    uv=np.clip(uv,(tile+.03)/[3,2],(tile+.97)/[3,2])
    uv[:,0]+=person//6
    projection=fade(center[0]-5.9,center[0]-.8,q[:,0])*fade(8.,5.4,abs(yz[:,0]))
    projection*=fade(9.6,5.1,yz[:,1])*fade(chin-1.45,chin+1.56,q[:,2])
    return uv,projection,center


def select(p,t,w,ids=None):
    if ids is not None:t=t[ids]
    keep,remap=np.unique(t.ravel(),return_inverse=True)
    return p[keep],remap.reshape(-1,3),w[keep],keep


def one(n,bone):
    result=np.zeros((n,19))
    result[:,bone]=1
    return result


class Citizen:
    def __init__(self,folder,person):
        self.items=[]
        self.profile=person
        q,parts,j,w,p,z0=fit(folder,person)
        self.joints=j
        self.style=CAST[person]
        hair,skin,hair_color,_,_,_,_,_,_=self.style
        self.female=bool(person%2)
        self.waist=j[1,2]+(12 if self.female else 10)
        self.bottom=j[10,2]+(-18 if self.female else 4)+(person%3)*2.4
        self.sleeve=.37+.086*(person%4)
        self.dress(q,parts,w)
        self.mantle()
        # Only include exposed skin. The covered torso, hips and upper legs
        # are never part of the generated render mesh.
        uv,blend,center=face_coords(q,parts,person)
        for label in ('body','helper-l-eye','helper-r-eye'):
            idx=parts[label]
            mask=None
            if label=='body':
                mask=(q[idx,2].mean(1)>j[3,2]-6.6)&(abs(q[idx,1].mean(1))<12.)
            v,t,b,ids=select(q,idx,w,mask)
            if label!='body':b=one(len(v),4)
            else:
                # Cut the hidden trapezius cleanly under the hem, with
                # enough overlap for a turn, frown or shout.
                axis=v[:,:2]-[j[3,0],0.]
                dist=np.maximum(.01,np.linalg.norm(axis,axis=1))
                opening=fade(j[3,2]+6.6,j[3,2]-.13,v[:,2])
                v[:,:2]-=unit(axis)*(opening*np.maximum(0.,dist-6.1))[:,None]
                b=b*(1.-opening[:,None])+one(len(v),2)*opening[:,None]
            cloth=np.tile(tint(skin),(len(v),1))
            cloth*=np.clip(.88+.016*(v[:,2]-j[3,2]),.75,1.04)[:,None]
            # Interpolate skin into the portrait in the shader. The UV is
            # valid even at a boundary, so there are no seams to (0,0).
            self.add('head',v,t,b,cloth,SKIN+126*blend[ids],uv[ids])
        body=parts['body']
        mid=q[body].mean(1)
        for s,r in ((1,6),(-1,13)):
            # Use the shoulder and elbow frame for the sleeve opening.
            span=j[r+1]-j[r]
            u=(mid-j[r])@span/span.dot(span)
            arm=(w[:,r:r+3].sum(1)[body].mean(1)>.53)&(u>self.sleeve-.14)
            lower=(mid[:,2]<self.bottom+4.1)&(s*mid[:,1]>0.)
            v,t,b,_=select(q,body,w,arm)
            self.add('arm',v,t,b,skin,SKIN)
            v,t,b,_=select(q,body,w,lower)
            self.add('calf',v,t,b,skin,SKIN)
            self.sandals(q,parts,w,r+5,s)
        hair_pos,hair_tri=fit_hair(folder,hair,p,z0)
        hair_pos,hair_tri,huv=hair_uv(folder,hair,hair_pos,hair_tri)
        # Comb loose fringe above the eyelid line. Longer sections that
        # reach the jaw are parted toward each ear rather than shortened.
        # Shape the whole fringe in head space. A short fringe has a
        # curved brow, and side locks continue down behind the cheekbone.
        # Preserve UV seam duplicates by using a deterministic part line.
        self.eye_center=center
        x,y,z=(hair_pos-center).T
        front=fade(-4.1,-.92,x)
        side=np.where(y+.14*np.sin(1.7*z)>.0,1.,-1.)
        long=fade(-.55,-5.7,z)*fade(3.4,6.,abs(y))
        hair_pos[:,1]+=side*front*long*np.maximum(0.,7.92-abs(y))
        spread=abs(hair_pos[:,1])
        middle=fade(7.66,5.88,spread)
        line=4.29-.049*spread**2+.27*np.sin(.83*y+person*.43)
        lift=front*middle*np.maximum(0.,line-z)
        hair_pos[:,2]+=lift
        hair_pos[:,0]-=front*(1.56*long+.24*lift+
                            middle*np.maximum(0.,x-2.31)*.52)
        hair_pos[:,1]+=middle*front*np.sin(.51*z+.74*person)*.19
        # Keep the roots attached to the scalp, with long ends following
        # the upper spine to avoid swinging through the neck.
        b=one(len(hair_pos),4)
        fall=fade(center[2]-6,center[2]-29,hair_pos[:,2])
        b[:,4]=1.-fall
        b[:,2]=fall*.77
        b[:,3]=fall*.23
        self.add('hair',hair_pos,hair_tri,b,hair_color,HAIR,huv)
        self.sway_phase=person*.371

    def add(self,kind,v,t,w,color,tag,uv=None):
        assert len(t)>0
        if isinstance(color,int):color=tint(color)
        cols=np.zeros((len(v),4))
        cols[:,:3]=color
        cols[:,3]=tag
        if uv is None:uv=np.zeros((len(v),2))
        assert np.allclose(w.sum(1),1.)
        self.items.append((kind,v,t.astype('i4'),w,uv,cols))

    def dress(self,q,parts,w):
        j=self.joints
        waist=self.waist
        _,_,_,pigment,dye,*_=self.style
        phase=self.profile*.451
        # Start with the garment helper. Crop at the anatomical neck seam
        # and on each upper arm. Shoulder loops follow the source weights.
        t=parts['helper-tights']
        pos=q[t].mean(1)
        shell=(pos[:,2]>waist-4.1)&(pos[:,2]<j[3,2]+.12)
        for a in (6,13):
            line=j[a+1]-j[a]
            u=(pos-j[a])@line/line.dot(line)
            arm=w[:,a:a+3].sum(1)[t].mean(1)
            shell&=(u<self.sleeve+.04)|(arm<.38)
        v,tri,b,ids=select(q,t,w,shell)
        n=normals(q,t)[ids]
        x,y,z=v.T.copy()
        radius=np.hypot((x-3.)/12,y/16)
        ang=np.arctan2(y,(x-3.)*1.32)
        arm=b[:,6:9].sum(1)+b[:,13:16].sum(1)
        # Cloth hangs from shoulder and waist. Release the fit across the
        # chest and keep narrow creases in the linen, including the back.
        rib=fade(waist-2,waist+6,z)*fade(j[3,2],j[3,2]-7,z)
        lower=fade(waist+18,waist+5,z)
        wrinkles=.81*np.sin(11*ang+.068*z)+.43*np.sin(17*ang+phase-.05*z)
        folds=rib*(1-arm)*(.78*wrinkles+.49*np.sin(3*ang+z*.54)*lower)
        space=1.57+1.57*lower+1.05*arm+1.04*self.female
        v+=n*(space+folds)[:,None]
        v[:,2]-=lower*1.05*(1-arm)
        v[:,0]+=fade(.92,.39,radius)*(1-arm)*fade(1,7,x)*1.42
        v[:,1]+=np.sign(y)*arm*.38
        free=fade(waist,waist+9,z)*fade(j[3,2]-4,j[3,2]-12,z)*(1-arm)
        right=np.clip(abs(y)/20.,0.,1.)
        profile=3.8+np.sqrt(1-right**2)*(15.8+.84*self.female)+.58*wrinkles
        v[:,0]+=np.maximum(0.,profile-v[:,0])*free*fade(5.,10.,x)*.84
        v[:,1]+=np.sign(y)*free*fade(9.,16.,abs(y))*1.12
        pull=fade(waist+10,waist,z)
        v[:,0]=v[:,0]*(1.-pull)+pull*(3.65+np.cos(ang)*12.7)
        v[:,1]=v[:,1]*(1.-pull)+pull*(np.sin(ang)*17.8)
        # Clavi run up the front and over both shoulders.
        stripe=fade(2.65,1.2,abs(abs(y)-(8.4+.79*np.sin(z*.1))))*(1-arm)
        stripes=stripe*fade(waist,waist+4,z)
        cols=tint(pigment)*(1.-stripes[:,None])+tint(dye)*stripes[:,None]
        cols*=np.clip(.96+.081*wrinkles-.088*arm,.76,1.04)[:,None]
        # Each sleeve and the collar continue the cut boundary of the
        # tunic and inherit its weights. No independently fitted cylinders.
        directed=np.concatenate((tri[:,[0,1]],tri[:,[1,2]],tri[:,[2,0]]))
        _,first,count=np.unique(np.sort(directed,axis=1),axis=0,return_index=True,return_counts=True)
        edges=directed[first[count==1]]
        next_id={end:start for start,end in edges}
        loops=[]
        while next_id:
            first_id=next(iter(next_id))
            chain=[first_id]
            while True:
                end=next_id.pop(chain[-1])
                if end==first_id:break
                chain.append(end)
            loops.append(np.array(chain))
        assert len(loops)==4,(self.profile,len(loops))

        def border(label,ids,levels,ring):
            points=[];colors=[]
            for radius,h,col in levels:
                points.append(ring(radius,h))
                colors.append(np.tile(tint(col),(len(ids),1)))
            v[ids]=points[0]
            self.rings(label,points,[b[ids]]*len(points),np.concatenate(colors),TRIM)

        for a in (6,13):
            ids=max(loops,key=lambda loop:b[loop,a].mean())
            assert b[ids,a].mean()>.90
            tangent=unit(j[a+1]-j[a])
            origin=j[a]+tangent*(np.linalg.norm(j[a+1]-j[a])*self.sleeve-1.42)
            delta=v[ids]-origin
            around=delta-(delta@tangent)[:,None]*tangent
            radial=unit(around)
            # The saw-tooth boundary of a triangular cut can locally go
            # backwards around the arm. Evenly distribute its arc lengths.
            normal=unit(np.cross(radial[0],tangent))
            if np.sum(np.cross(radial,np.roll(radial,-1,0))@tangent)>0:normal=-normal
            theta=np.arange(len(ids))*2*np.pi/len(ids)
            phase_angle=np.arctan2(radial@normal,radial@radial[0])-theta
            theta+=np.angle(np.exp(1j*phase_angle).mean())
            radial=np.cos(theta[:,None])*radial[0]+np.sin(theta[:,None])*normal
            radii=np.clip(np.linalg.norm(around,axis=1),7.8,10.4)
            radius=.44*radii+.28*(np.roll(radii,-1)+np.roll(radii,1))
            uneven=np.sin(radial[:,2]*3.8+radial[:,0]*4.5+phase)
            seam=origin+radial*radius[:,None]+tangent*(.49*uneven)[:,None]
            b[ids]=one(len(ids),a)
            border('cuff',ids,((0.,0.,pigment),(.32,.26,dye),(.38,.69,0xd9b271),(.41,1.05,dye),
                   (.59,3.18,dye),(.54,3.57,0xd8bb81),(.41,3.91,dye),(-.49,4.06,dye),(-2.95,3.72,0x482a21)),
                   lambda off,t:seam+tangent*t+radial*off)

        neckline=max(loops,key=lambda loop:v[loop,2].mean())
        ray=v[neckline,:2]-[j[3,0],.0]
        # Re-thread along the winding of the cut. Individual triangles
        # around the neck can backtrack by more than eight degrees.
        raw=np.unwrap(np.arctan2(ray[:,1],ray[:,0]))
        arc=np.arange(len(neckline))*np.sign(raw[-1]-raw[0])*2*np.pi/len(neckline)
        arc+=np.angle(np.exp(1j*(raw-arc)).mean())
        assert np.allclose(np.sum(np.exp(1j*arc)),0.,atol=1e-7)
        def neck_ring(r,h):
            bow=4.18*np.clip(np.cos(arc),0,1)**1.14
            return j[3]+np.stack((r*np.cos(arc),r*.988*np.sin(arc),h-bow),1)
        # The skin at the base of the neck, the opening and the first
        # strip of shoulder cloth share the same deformation frame.
        axis=v[:,:2]-[j[3,0],0.]
        dist=np.maximum(.01,np.linalg.norm(axis,axis=1))
        bow=4.18*np.clip(axis[:,0]/dist,0,1)**1.14
        h=v[:,2]-j[3,2]+bow
        near=fade(16.5,10.6,dist)*fade(-11.,-2.,h)
        v[:,:2]+=unit(axis)*(near*np.maximum(0.,11.86-dist))[:,None]
        v[:,2]-=near*np.maximum(0.,h+.54)
        b=b*(1.-near[:,None])+one(len(v),2)*near[:,None]
        b[neckline]=one(len(neckline),2)
        border('collar',neckline,((10.92,-.03,pigment),(10.58,.35,dye),(10.38,.56,0xe0bf81),(10.13,.59,dye),
               (8.28,.99,dye),(8.04,1.09,0xc2a469),(7.81,1.14,dye),(7.28,1.04,dye),(4.58,-.62,dye)),neck_ring)
        vertical=fade(waist+1.,waist+8.,z)*fade(j[3,2]-3.,j[3,2]-13.,z)
        crease=vertical*(1-arm)*(.5*np.sin(7.6*ang+.49*z+phase)+.21*np.sin(19.5*ang-.31*z))
        crease[np.unique(edges)]=0
        v+=n*crease[:,None]
        self.add('tunic',v,tri,b,cols,CLOTH)
        theta=np.arange(48)*(np.pi/24)
        cos=np.cos(theta);sin=np.sin(theta)
        def band(name,levels,color,tag,slope=0.):
            points=[];weights=[]
            for z,r1,r2 in levels:
                tilt=slope*sin
                z0=z+tilt
                points.append(np.stack([3.7+r1*cos,r2*sin,z0],1))
                bend=one(len(theta),1)
                bend[:,1]=.73;bend[:,2]=.27
                weights.append(bend)
            self.rings(name,points,weights,color,tag)

        band('belt',[(waist-4.8,14.2,19.6),(waist-4.25,14.46,19.81),
                     (waist-.35,14.25,19.8),(waist+.42,13.89,19.21)],
             0x63341d if not self.female else dye,LEATHER if not self.female else TRIM,.86)
        band('trim',[(waist-1.36,14.42,19.97),(waist-.84,14.48,20.)],0xc09349,BRONZE,.86)
        # The skirt helper gives the real hip perimeter. Re-thread its
        # cross-sections for continuous pleats and a double turned hem.
        sk=q[np.unique(parts['helper-skirt'])]
        points=[];weights=[]
        levels=np.r_[0.,.028,.058,np.linspace(.10,1.,14)]
        for h in levels:
            z=self.bottom+h*(waist-self.bottom)
            section=sk[np.argsort(abs(sk[:,2]-z))[:36]]
            rx=max((np.ptp(section[:,0])*.5+1.45),12.8)
            ry=max((np.ptp(section[:,1])*.5+1.2),17.95)
            rx=min(16.3,rx)
            ry=min(23.7,ry)
            hip=fade(.75,.98,h)
            rx=rx*(1.-hip)+12.65*hip
            ry=ry*(1.-hip)+17.89*hip
            fold=(np.cos(12*theta+.013*z)+.37*np.sin(17*theta-.038*z+phase))*((1.-h)*1.55+.38)
            front=np.maximum(cos,0)
            spread=fade(.89,.32,h)
            rr=fold+spread*1.7
            x=3.55+(rx+rr)*cos+front*spread*1.25
            y=(ry+rr)*sin
            u=z+(1.-h)*(np.sin(theta*3+.6*phase)+sin*.66)+h*.83*sin
            points.append(np.stack([x,y,u],1))
            bw=one(len(theta),1)
            knee=fade(waist-4.,j[10,2]+6.,z)
            femur=knee*(.63+.37*fade(-.93,.66,cos))
            shin=fade(j[10,2]+4.,j[10,2]-17.,z)*(.12+.88*front)
            right=fade(-7.,7.,y)
            bw[:,1]=1.-femur
            bw[:,9]=femur*right*(1.-shin)
            bw[:,16]=femur*(1.-right)*(1.-shin)
            bw[:,10]=femur*right*shin
            bw[:,17]=femur*(1.-right)*shin
            weights.append(bw)
        self.rings('skirt',points,weights,pigment,CLOTH)
        for line in points[1:3]:
            line[:,0]+=.32*cos
            line[:,1]+=.32*sin
        self.rings('hem',points[1:3],weights[1:3],dye,TRIM)


    def mantle(self):
        """A cross-body wrap, with folds turning over the left shoulder."""
        p=self.profile
        if p in (2,4,8):return
        j=self.joints
        shoulder=j[3,2]-1.65
        waist=self.waist
        layers=48
        width=23
        line=np.linspace(-.54,np.pi+.36,layers)
        u=np.linspace(0.,1.,width)
        a,b=np.meshgrid(line,u,indexing='ij')
        top=fade(1.05,-.09,a)
        below=fade(.88,2.45,a)
        mid=fade(.21,1.,a)*fade(2.92,2.,a)
        bend=np.power(np.maximum(.001,np.sin(np.clip(a,0,np.pi)*.5)),1.33)
        fall=waist+3.2+(shoulder-waist)*np.maximum(0,1-bend)
        z=fall+top*1.56+(b-.46)*((13.+p%3*2)*mid+8.9*below)
        z-=np.maximum(0,-a)*21.2
        # Folds run lengthwise, pinching at the fibula and fanning out
        # toward the upper hip. The broad lower edge is differently dyed.
        fold=np.cos(b*6.3*np.pi+.36*np.sin(a*2.6))
        wrinkle=np.sin(b*12.42*np.pi+.94*np.cos(3.*a))
        drape=fold*(.64+.42*mid)+.32*wrinkle
        z+=.68*drape+.31*np.sin(3*a+p*.6)
        across=4.8-(1.-top)*1.3
        width_y=19.7+.71*drape+mid*1.52
        y=-np.cos(a)*width_y+top*(5.9+8.95*(b-.51))
        y+=np.sin(a)*across*(b-.46)
        x=3.7+np.sin(a)*(17.7+drape+.78*top+mid*(2.1 if self.female else .34))
        x+=5.9*np.sin(a*1.53)*top+mid*1.35
        v=np.stack([x,y,z],-1).reshape(-1,3)
        # Shared pelvis/torso weighting keeps the sash in contact in
        # seated poses. Only the topmost gather follows the clavicle.
        weights=one(len(v),2)
        hips=fade(waist+12,waist-6,v[:,2])*.78
        anchor=.34*top.ravel()
        weights[:,1]=hips
        weights[:,2]=1.-hips-anchor
        weights[:,12]=anchor
        # Wrap the gathered end over the real shoulder and fasten the
        # cloth close to the tunic. The projecting shoulder differs
        # significantly with body size and the measurement of the arm.
        shell,tri,skin=next(t[1:4] for t in self.items if t[0]=='tunic')
        from scipy.ndimage import gaussian_filter1d
        midpoints=(shell[tri[:,0]]+shell[tri[:,1]]+shell[tri[:,2]])/3.
        labels=(skin[tri[:,0]]+skin[tri[:,1]]+skin[tri[:,2]])/3.
        fit=labels[:,6:9].sum(1)+labels[:,13:16].sum(1)<.56
        mesh=np.concatenate([shell[(skin[:,6:9].sum(1)+skin[:,13:16].sum(1))<.56],midpoints[fit]])
        bone_map=np.concatenate([skin[(skin[:,6:9].sum(1)+skin[:,13:16].sum(1))<.56],labels[fit]])
        direction=np.stack([np.sin(a),-np.cos(a)*(1.-.76*top),top*np.exp(-12.*a*a)],2).reshape(-1,3)
        direction=unit(direction)
        for _ in range(2):
            dist,indices=cKDTree(mesh).query(v,k=7)
            blend=1./(.64+dist**2)
            blend/=blend.sum(1,keepdims=True)
            targets=np.sum(mesh[indices]*blend[:,:,None],1)
            shade_w=np.sum(bone_map[indices]*blend[:,:,None],1)
            clearance=((v-targets)*direction).sum(1)
            goal=1.52+.61*drape.ravel()
            lift=gaussian_filter1d((goal-clearance).reshape(layers,width),1.4,axis=0)
            lift=gaussian_filter1d(lift,1.6,axis=1).ravel()
            v+=direction*(lift*.77)[:,None]
        weights=weights*.22+shade_w*.78
        shade=[0x893534,0xd19e4d,0x86433b,0x75474c,0x955335,0x365d64,
               0xc9aa72,0xb68d48,0x673329,0xd9c8a8,0x8d3531,0x684654][p]
        edge=fade(.125,.032,b)+fade(.89,.975,b)
        gold=tint(0xd8b777)
        color=tint(shade)*(1.-.68*edge[:,:,None])+gold*.68*edge[:,:,None]
        color*=np.clip(.84+.15*fold+.052*wrinkle,.65,1.06)[:,:,None]
        r=(np.arange(layers-1)*width)[:,None]+np.arange(width-1)[None,:]
        triangles=np.concatenate([np.stack([r,r+width,r+1],-1).reshape(-1,3),
                                  np.stack([r+1,r+width,r+width+1],-1).reshape(-1,3)])
        self.add('palla',v,triangles,weights,color.reshape(-1,3),TRIM)
        # A chased bronze pin at the upper gather. Radii vary with person.
        row=13
        pivot=v[row*width+width//2]
        center=pivot+np.array([1.22,-.85,.51])
        circle=np.arange(24)*np.pi/12
        points=[]
        for t,radius in ((-.51,1.64),(-.16,2.38),(.21,2.32),(.38,1.83),(.71,1.68),(1.31,.79),(1.52,.044)):
            radius*=.78 if p%3 else 1.03
            ring=np.stack([np.full_like(circle,t),radius*np.cos(circle),radius*np.sin(circle)],1)
            points.append(center+ring)
        self.rings('pin',points,[np.tile(weights[row*width+width//2],(24,1))]*7,0xc0995a,BRONZE)

    def rings(self,name,points,weights,color,tag):
        n=len(points[0])
        tri=[]
        for layer in range(1,len(points)):
            a=(layer-1)*n+np.arange(n)
            b=(layer-1)*n+(np.arange(n)+1)%n
            tri.extend([np.stack([a,b,b+n],1),np.stack([a,b+n,a+n],1)])
        self.add(name,np.concatenate(points),np.concatenate(tri),np.concatenate(weights),color,tag)

    def sandals(self,q,parts,w,foot,side):
        j=self.joints
        theta=np.arange(30)*(2*np.pi/30)
        u=np.cos(theta);v=np.sin(theta)
        length=13.25 if self.female else 14.4
        center=j[foot]+[6.18,0,0]
        points=[]
        for z,r in ((.28,.18),(.28,.96),(1.65,1.),(1.92,.91)):
            points.append(np.stack([center[0]+u*length*r,center[1]+(5.35+u*1.2)*v*r,z+u*0],1))
        self.rings('sole',points,[one(len(u),foot)]*4,0x45281a,LEATHER)
        for idx,x in enumerate((.3,8.1)):
            points=[]
            for delta in (-1.5,1.5):
                points.append(np.stack([center[0]+x+delta+side*v*1.45,
                                         center[1]+(5.34+.39*idx)*u,2.+(7.-idx*3.4)*v],1))
                points[-1][:,2]=np.maximum(points[-1][:,2],1.43)
            self.rings('strap',points,[one(len(u),foot)]*2,0x754325,LEATHER)


@lru_cache(maxsize=12)
def hair_corners(folder,name):
    with zipfile.ZipFile(folder/'makehuman_system_assets.zip') as z:
        lines=z.read(f'hair/{name}/{name}.obj').decode('utf-8').splitlines()
    uvs=[]
    faces=[]
    for line in lines:
        if line.startswith('vt '):
            _,x,y,*_=line.split()
            uvs.append((float(x),1-float(y)))
        if line.startswith('f '):
            keys=[tuple(int(n)-1 for n in a.split('/')[:2]) for a in line[2:].split()]
            faces.extend((keys[0],keys[i],keys[i-1]) for i in range(2,len(keys)))
    pairs,tri=np.unique(np.array(faces).reshape(-1,2),axis=0,return_inverse=True)
    return pairs[:,0],tri.reshape(-1,3),np.array(uvs)[pairs[:,1]]


def hair_uv(folder,name,p,t):
    ids,tri,uv=hair_corners(folder,name)
    assert len(tri)==len(t)
    return p[ids],tri,uv


def export_hair(folder):
    dest=ROOT/'ArtSource'/'CrowdHair'
    dest.mkdir(exist_ok=True,parents=True)
    with zipfile.ZipFile(folder/'makehuman_system_assets.zip') as z:
        for name in sorted({s[0] for s in CAST}):
            prefix='hair/'+name+'/'
            mat=z.read(prefix+name+'.mhmat').decode()
            image=next(line.split()[-1] for line in mat.splitlines() if line.startswith('diffuseTexture '))
            data=z.read(prefix+image)
            assert data.startswith(b'\x89PNG')
            (dest/(name+'.png')).write_bytes(data)


if __name__=='__main__':
    import sys
    folder=Path(sys.argv[1])
    export_hair(folder)
    for i in range(12):
        person=Citizen(folder,i)
        sizes=[sum(len(b[k]) for b in person.items) for k in (1,2)]
        print('portrait',i,CAST[i][0],*sizes,flush=True)
