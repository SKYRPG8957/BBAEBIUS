"""Build three detail levels of instanced spectators for UE with vertex motion textures.

Consumes the private meshes exported by CrowdSource.py, spectator portraits
and the local 65-bone motion bank. No source body meshes are shipped separately.
"""
from argparse import ArgumentParser
from pathlib import Path
import struct
import numpy as np
import fast_simplification
from scipy.spatial import cKDTree
from scipy.spatial.transform import Rotation
from Retarget import PARENT, point_axis, vec, norm, unit

ROOT=Path(__file__).resolve().parents[1]
FIELD=ROOT/'Content'/'Field'
PIGMENTS=(0x883127,0xdfb98a,0x3f6a70,0x884436,0x756148,0xdbc8a1,
          0x66413f,0x6e755c,0xc6954b,0xe0ceb9,0x42455a,0x924722)
SKIN=(0xb37450,0xd39370,0x78452f,0xce926b,0xcc895e,0xce8763)
HAIR=(0x402b23,0x241a15,0x241b1b,0xa4948c,0x814629,0x492819)
STEPS=24
WIDTH=1024


def colors(c):
    return np.array([(c>>16)&255,(c>>8)&255,c&255])/255.


def heads():
    with (FIELD/'Spectators.bin').open('rb') as f:
        for _ in range(6):
            n,t=struct.unpack('<II',f.read(8))
            pts=np.fromfile(f,'<f4',n*5).reshape(-1,5)
            tris=np.fromfile(f,'<i4',t*3).reshape(-1,3)
            yield pts[:,:3].copy(),tris,pts[:,3:]


def clips():
    with (FIELD/'Movement.bin').open('rb') as f:
        code,count,bones=struct.unpack('<4sHH',f.read(8))
        assert code==b'BMC1' and bones==18
        for _ in range(count):
            n,hz=struct.unpack('<HH',f.read(4))
            pose=np.fromfile(f,'<i2',n*75).reshape(n,-1)
            yield Rotation.from_quat(pose[:,3:].reshape(-1,4)).as_matrix().reshape(n,18,3,3)


def compact(p,w,t,uv,cell):
    # Spatial clustering is restricted to each garment. Preserve head texture
    # seams and never fuse the two hands in a clap.
    ids=np.floor(p/cell+.5).astype('i4')
    _,inverse=np.unique(ids,axis=0,return_inverse=True)
    inverse=inverse.reshape(-1)
    def mean(a):
        c=np.zeros((inverse.max()+1,a.shape[1]))
        np.add.at(c,inverse,a)
        return c/np.bincount(inverse)[:,None]
    tri=inverse[t]
    tri=tri[(tri[:,0]!=tri[:,1])&(tri[:,2]!=tri[:,1])&(tri[:,0]!=tri[:,2])]
    if not len(tri):
        return
    _,select=np.unique(np.sort(tri,axis=1),axis=0,return_index=True)
    tri=tri[select]
    use,remap=np.unique(tri.ravel(),return_inverse=True)
    return mean(p)[use],mean(w)[use],remap.reshape(-1,3),mean(uv)[use]


def weighted(count,bone):
    w=np.zeros((count,19))
    w[:,bone]=1
    return w


class Figure:
    def __init__(self,model,portrait,person,distant):
        self.joints=model['joints']
        self.pieces=[]
        self.coarse=distant
        fem=person in (1,3,5)
        skin,hair=SKIN[person],HAIR[person]
        palette=PIGMENTS[(person*5+int(distant)*3)%12]
        accent=PIGMENTS[(person*5+4)%12]
        w0=18 if fem else 26
        head=self.joints[4]
        chest=self.joints[2,2]
        neck=self.joints[3,2]
        def from_source(key,shade,voxel,top=None):
            p,w,t,uv=(model[key+'_'+kind] for kind in ('p','w','t','uv'))
            if top:
                t=t[p[t,2].mean(axis=1)<top]
            self.add(p,w,t[:,[0,2,1]],shade,voxel*(1.6 if distant else 1.))
        if not fem:
            from_source('01',skin,3.,neck+2.8)
            from_source('02',palette,3.6)
            from_source('03',palette,4.1)
        else:
            for s in ['.L','.R']:
                for k,c in [('Sleeve',palette),('Hand',skin),('Trouser',0x725643),('Shoe',0x452b1a)]:
                    from_source(k+s,c,2.8)
            from_source('Wrap',palette,3.2)
            from_source('Belt',0x482b1a,2.)
            if not distant:
                from_source('Chignon',hair,2.3)
        # A continuous neckline overlaps the jaw, clavicle and garment.
        self.loft([(neck-10,11,11),(neck-1,7,7),(head[2]+3,6.3,6.6)],
                  skin,[2,3,4],8 if distant else 15,0.)
        hp,ht,huv=portrait
        hp=hp*np.array([.89 if fem else 1.,.92 if fem else 1.,.94 if fem else 1.])+head
        self.add(hp,weighted(len(hp),4),ht,skin,4.1 if distant else 1.66,huv)
        # A low crown and side locks wrap over the rear projection.
        z=head[2]
        self.loft([(z-1,5.8,6.7),(z+5.,10.6,9.),
                   (z+12.,10.1,9.4),(z+16.2,8.4,8.2),(z+19.9,.3,.3)],
                  hair,[4]*5,7 if distant else 14,.45,back=True)
        hip=self.joints[1,2]
        hem=hip-(65 if fem else 33+person*4)
        skirt=len(self.pieces)
        self.loft([(hem,20,w0+6),(hem+3,19.5,w0+6),(hip-7,17,w0+2),
                   (hip+4,18,w0+1),(hip+9,16,w0-2)],
                  palette,[1]*5,11 if distant else 28,2.7)
        self.loft([(hem+.8,20.5,w0+6.7),(hem+3.1,20.1,w0+6.6)],
                  0xd0a465,[1,1],11 if distant else 28,2.7)
        # Turn the hem over both knees while the pelvis settles on the seat.
        for xp,weights,*_ in self.pieces[skirt:]:
            for idx,(x,y,z) in enumerate(xp):
                front=np.clip((x+14.)/25.,0.,1.)
                knee=np.clip((hip-z)/30.,0.,1.)
                lean=(.56+.44*front)*knee
                weights[idx,1]=1.-lean
                weights[idx,9]=lean*np.clip(.5+y*.15,0.,1.)
                weights[idx,16]=lean-weights[idx,9]
        self.loft([(hip+6,18,w0+1),(hip+12,18.8,w0+1)],0x533122,[1,1],
                  10 if distant else 19,.3)
        self.loft([(hip+11,18.7,w0+1),(chest+9,19,w0+1),(neck-11,17,w0+2),
                   (neck-4,13,w0),(neck-2,11,9)],
                  palette,[1,2,2,2,3],10 if distant else 24,1.32)
        self.loft([(neck-9,16.8,w0+1),(neck-6,15.3,w0+1),(neck-3,12.5,13),(neck-1,9,9)],
                  accent,[2,2,2,3],10 if distant else 23,1.5,slant=6.)


    def add(self,p,w,t,shade,cell=0,uv=None):
        face=uv is not None
        if not face:
            uv=np.zeros((len(p),2))
        if cell:
            result=compact(p,w,t,uv,cell)
            if result is None:
                return
            p,w,t,uv=result
        # Store sRGB tints and use a reserved zero atlas coordinate on cloth.
        rgb=np.tile(colors(shade),(len(p),1))
        if face:
            # All projections use a separate face atlas. The nape fades into hair.
            behind=p[:,0]<self.joints[4,0]-2.
            uv[behind]=0
            rgb[behind]*=.26
        self.pieces.append((p,w,t,uv,rgb))

    def loft(self,shape,shade,joints,sides,pleat,back=False,slant=0.):
        p=[];t=[];w=[];tone=[]
        for row,(z,a,b) in enumerate(shape):
            for k in range(sides):
                T=2*np.pi*k/sides
                fold=pleat*(.54*np.cos(T*9+.016*z)+.49*np.sin(5*T-.01*z))
                h=z+np.sin(T)*slant
                x=np.cos(T)*(a+fold)
                if back:
                    # Keep facial features clear under the hairline.
                    if row<2:
                        x=x*.64-4.2
                    elif row==2:
                        x=x*.8-1.6
                    else:
                        x-=.6
                p.append([x,(b+fold)*np.sin(T),h])
                weight=weighted(1,joints[row])[0]
                if row and joints[row]!=joints[row-1]:
                    weight*=.74
                    weight[joints[row-1]]+=.26
                w.append(weight)
                tone.append(colors(shade)*np.clip(.925+.09*fold,.65,1.1))
                if row:
                    a0=(row-1)*sides+k
                    b0=(row-1)*sides+(k+1)%sides
                    t.extend([(a0,b0,b0+sides),(a0,b0+sides,a0+sides)])
        self.pieces.append((np.array(p),np.array(w),np.array(t),np.zeros((len(p),2)),np.array(tone)))

    def collect(self):
        count=0;tri=[]
        for p,w,t,uv,c in self.pieces:
            tri.append(t+count)
            count+=len(p)
        pos,weights,_,uv,shade=map(np.concatenate,zip(*self.pieces))
        tri=np.concatenate(tri)
        # Include a gradient of occlusion on feet and on cloth below the sash.
        shade*=np.clip(.69+pos[:,2,None]*.0026,.53,1.)
        pos[:,2]-=np.min(pos[:,2])
        return pos,weights,tri,uv,shade


def target_arm(pose,ref,j,goal):
    # Geometric shoulder/elbow correction for the wave and clap peaks.
    s=1 if j==6 else -1
    a,b=ref[j+1]-ref[j],ref[j+2]-ref[j+1]
    A,B=norm(a),norm(b)
    line=unit(goal-ref[j])
    D=np.clip(norm(goal-ref[j]),abs(A-B)+.02,A+B-.01)
    x=(D*D+A*A-B*B)/(2*D)
    pole=np.array([-.23,.96*s,-1.1])
    pole=unit(pole-line*line.dot(pole))
    v=x*line+pole*np.sqrt(max(0.,A*A-x*x))
    pose[j]=point_axis(a,v)
    pose[j+1]=point_axis(b,line*D-v)
    pose[j+2]=pose[j+1]


def body_motion(ref,person,mode,t,actions):
    seated=mode==0
    mode=0 if mode==3 else mode
    index=(20,18,16+(person%2))[mode]
    track=actions[index]
    phase=(person*.153+t)%1.
    cursor=.5-.5*np.cos(2*np.pi*phase)
    start=int(len(track)*(.055+.096*person))
    frame=int(start+min(105,len(track)-1-start)*cursor)
    amt=(.44,.58,.88)[mode]
    local=Rotation.from_rotvec(Rotation.from_matrix(track[frame]).as_rotvec()*amt).as_matrix()
    m=np.repeat(np.eye(3)[None],19,axis=0)
    turn=np.sin((t+person*.193)*np.pi*2)
    m[2]=Rotation.from_euler('y',(.037,.03,.19)[mode]+turn*.035).as_matrix()
    for j in [3,4,5,6,7,8,12,13,14,15]:
        m[j]=m[PARENT[j]]@local[j-1]
    m[4]=Rotation.from_euler('zy',[.17*turn,.015+turn*.061]).as_matrix()@m[4]
    lift=0.
    if mode==1:
        if person%3==0:
            # Clap. Palms approach one another twice per cycle.
            gap=3.6+12*(1.-np.cos(4*np.pi*t))
            for j,s in [(6,1),(13,-1)]:
                reach=32 if person==3 else 47
                target_arm(m,ref,j,np.array([reach,gap*s,ref[j,2]+8+5*turn]))
        else:
            for j,s in [(6,1),(13,-1)]:
                reach=norm(ref[j+1]-ref[j])+norm(ref[j+2]-ref[j+1])
                beat=np.sin(2*np.pi*t+.78*s)
                target_arm(m,ref,j,ref[j]+np.array([21+12*beat,s*(9*turn+3),reach*(.676+.21*beat)]))
            lift=4.6*max(0.,turn)
    if mode==2 and person%2:
        target_arm(m,ref,6,np.array([43+11*turn,19.,ref[6,2]+16*turn]))
    if mode==2 and person%2==0:
        for j,s in [(6,1),(13,-1)]:
            target_arm(m,ref,j,ref[j]+np.array([43.+4*turn,s*(6.+5*turn),24*turn+3]))
    pelvis=np.zeros(3)
    if seated:
        # Solid geometry is at the rear of a 74 cm tread. Plant both soles,
        # place weight on the next step and lean in over the knees.
        height=55.
        pelvis[:]=(-32.,0.,height-ref[1,2])
        m[2]=Rotation.from_euler('y',.2+.066*turn).as_matrix()
        for i in [3,4,5,6,7,8,12,13,14,15]:
            m[i]=m[PARENT[i]]@local[i-1]
        for j,s in [(9,1.),(16,-1.)]:
            a=ref[j+1]-ref[j]
            b=ref[j+2]-ref[j+1]
            goal=ref[j+2]-ref[j]-pelvis+np.array([7.,s*3.,0.])
            axis=unit(goal)
            d=min(norm(goal),norm(a)+norm(b)-.02)
            k=(norm(a)**2-norm(b)**2+d*d)/(2*d)
            pole=np.array([1.,s*.12,1.])
            bend=unit(pole-axis*pole.dot(axis))
            thigh=axis*k+bend*np.sqrt(max(.0,norm(a)**2-k*k))
            m[j]=point_axis(a,thigh)
            m[j+1]=point_axis(b,axis*d-thigh)
        for j,s in [(6,1),(13,-1)]:
            bonus=3.+3.*turn if person in (1,4) else 0.
            target_arm(m,ref,j,np.array([35+5*turn,s*(17.+turn),ref[j,2]-23.+bonus]))
    # Forward kinematics in each performer's native bind pose.
    joints=ref.copy()
    for i in range(1,19):
        parent=PARENT[i]
        joints[i]=joints[parent]+m[parent]@(ref[i]-ref[parent])
    joints+=pelvis
    joints[:,2]+=lift
    return m,joints


def skin(x,w,ref,pose,joints):
    result=np.zeros_like(x)
    for i in range(19):
        use=w[:,i]>.0001
        if use.any():
            placed=(x[use]-ref[i])@pose[i].T+joints[i]
            result[use]+=placed*w[use,i,None]
    return result



def reduce_lod(figure,budget):
    """Collapse edges with quadric error, remap attributes within each garment."""
    count=sum(len(x[2]) for x in figure.pieces)
    out=[]
    for p,w,t,u,rgb in figure.pieces:
        n=max(8,round(len(t)*budget/count))
        if len(t)>n:
            pts,tri=fast_simplification.simplify(p.astype('f8'),t.astype('i4'),target_count=n,agg=8.)
            if len(tri)>=5:
                _,hit=cKDTree(p).query(pts)
                p,t=pts,tri
                w,u,rgb=w[hit],u[hit],rgb[hit]
        out.append((p,w,t,u,rgb))
    figure.pieces=out


def geometry(x,t):
    a,b,c=x[t].transpose(1,0,2)
    faces=np.cross(b-a,c-a)
    n=np.zeros_like(x)
    for j in range(3):
        np.add.at(n,t[:,j],faces)
    n[np.linalg.norm(n,axis=1)<1e-5]=[0.,0.,1.]
    n/=np.linalg.norm(n,axis=1)[:,None]
    return n


def bake(f,figure,person,lod,actions):
    if lod:
        reduce_lod(figure,(0,1020,280)[lod])
    x,w,t,uv,rgb=figure.collect()
    assert len(t)>100 and np.allclose(w.sum(axis=1),1.)
    count=len(x)
    rows=(count+WIDTH-1)//WIDTH
    total=4*STEPS
    table=np.zeros((total,rows*WIDTH,4),dtype='<f2')
    ref=figure.joints
    for index in range(total):
        m,k=divmod(index,STEPS)
        pose,joints=body_motion(ref,person,m,k/STEPS,actions)
        placed=skin(x,w,ref,pose,joints)
        assert np.isfinite(placed).all()
        if index==STEPS*3:
            base=placed.copy()
        table[index,:count,:3]=placed
    table[:,:count,:3]-=base
    assert abs(table).max()<205
    normals=geometry(base,t)
    # Cloth is sampled from rest space so the weave remains attached.
    weave=np.column_stack([(x[:,1]+x[:,0]*.36)/68.,(x[:,2]-x[:,0]*.14)/68.])
    packed=np.zeros(count,dtype=[('pos','<f4',3),('normal','<f4',3),
                                 ('uv','<f4',2),('cloth','<f4',2),('tint','u1',4)])
    packed['pos']=base
    packed['normal']=normals
    packed['uv']=uv
    packed['cloth']=weave
    packed['tint'][:,:3]=np.rint(np.clip(rgb,0,1)**2.2*255.)
    packed['tint'][:,3]=255
    f.write(struct.pack('<III',count,t.size,rows))
    packed.tofile(f)
    t[:,[0,2,1]].astype('<u4').tofile(f)
    table.tofile(f)
    print(f'LOD {lod} profile={person} vertices={count} triangles={len(t)} '
          f'seat={table[0,:count,2].min():.0f} raise={table[:,:,:3].max():.0f}',flush=True)


def run(folder):
    models=[np.load(folder/f'cast{i}.npz') for i in range(2)]
    portraits=list(heads())
    actions=list(clips())
    path=FIELD/'Crowd.bin'
    tmp=path.with_suffix('.tmp')
    with tmp.open('wb') as f:
        f.write(struct.pack('<4sHH',b'BCW2',18,STEPS))
        for lod in range(3):
            for person in range(6):
                rig=Figure(models[person%2],portraits[person],person,lod==2)
                bake(f,rig,person,lod,actions)
    tmp.replace(path)
    print('CROWD READY bytes',path.stat().st_size)


if __name__=='__main__':
    arg=ArgumentParser()
    arg.add_argument('folder',type=Path)
    run(arg.parse_args().folder)
