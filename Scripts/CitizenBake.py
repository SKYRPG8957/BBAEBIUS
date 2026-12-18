"""Bake our fitted spectators and measured motions into a UE crowd data file.

One vertex animation texture per profile, shared by all detail levels. Positions
are half-float displacements in cm. The W channel stores an 11-bit octahedral
normal, exact as an integer in a half. No per-spectator animation ticks.
"""
import os
os.environ['OPENBLAS_NUM_THREADS']='1'
os.environ['OMP_NUM_THREADS']='1'
from argparse import ArgumentParser
import json
from pathlib import Path
import struct
import numpy as np
import fast_simplification
from scipy.spatial import cKDTree, ConvexHull
from CitizenBody import (Citizen, CAST, FIELD, normals, unit, export_hair,
                         SKIN, HAIR, CLOTH, TRIM, LEATHER, BRONZE, one, fade)
from CitizenMotion import STEPS, MODES, tracks
from CitizenDigits import Fingers
from CitizenFace import CitizenFace

WIDTH=1024
LIMITS=(
    dict(tunic=2500,cuff=330,collar=740,belt=164,trim=80,skirt=1200,hem=80,
         head=3480,arm=1544,calf=430,sole=86,strap=52,hair=9000,palla=2230,pin=294),
    dict(tunic=415,cuff=30,collar=66,belt=52,skirt=285,hem=48,
         head=445,arm=218,calf=104,sole=36,hair=252,palla=268),
    dict(tunic=104,skirt=74,head=88,arm=43,calf=23,hair=58,palla=56),
    dict(tunic=55,skirt=32,head=36,arm=24,calf=14,hair=32,palla=22))
LEVELS=len(LIMITS)
PACKED=np.dtype([('pos','<f4',3),('normal','<f4',3),('uv','<f4',2),
                 ('weave','<f4',2),('tint','u1',4),('rig','u1',4)])


def coarse_hair(body,v,tri,w,uv,cols):
    # A solid cap survives subpixel coverage at distance. Fit it to the
    # measured hair envelope, keeping the forehead and ear line clear.
    x,y,z=(v-body.joints[4]).T
    upper=z>np.clip(.44*x+2.,.02,8.)
    pts=v[upper]
    hull=ConvexHull(pts)
    t=hull.simplices.copy()
    normal=normals_for_faces(pts,t)
    reverse=np.einsum('ij,ij->i',normal,hull.equations[:,:3])<0
    t[reverse]=t[reverse,::-1]
    used,remap=np.unique(t.ravel(),return_inverse=True)
    pts=pts[used]
    c=cols[upper][used].copy()
    c[:,3]=HAIR-8
    return pts,remap.reshape(-1,3),one(len(pts),4),np.zeros((len(pts),2)),c


def normals_for_faces(v,t):
    a,b,c=v[t].transpose(1,0,2)
    return np.cross(b-a,c-a)


def reduce(body,lod):
    budget=LIMITS[lod]
    chunks=[]
    tris=[]
    start=0
    for label,v,t,w,uv,c in body.items:
        limit=budget.get(label,0)
        if not limit:continue
        if label=='head' and len(v)<120:
            if lod>1:continue
            if lod:limit=32
        if label=='hair' and lod:
            v,t,w,uv,c=coarse_hair(body,v,t,w,uv,c)
        if len(t)>limit:
            pos,tri=fast_simplification.simplify(
                np.ascontiguousarray(v,'f8'),np.ascontiguousarray(t,'i4'),target_count=limit,agg=7.)
            if len(tri)<3:continue
            # Interpolate continuous fields within this surface only. A
            # collapsed hand cannot inherit from a neighbouring fold of cloth.
            dist,near=cKDTree(v).query(pos,k=3)
            blend=1./np.maximum(.0001,dist)**2
            blend/=blend.sum(1,keepdims=True)
            def transfer(field):return (field[near]*blend[:,:,None]).sum(1)
            w,uv,c=transfer(w),transfer(uv),transfer(c)
            v,t=pos,tri
        chunks.append((v,w,uv,c))
        tris.append(t+start)
        start+=len(v)
    v,w,uv,c=map(np.concatenate,zip(*chunks))
    t=np.concatenate(tris)
    w/=w.sum(1,keepdims=True)
    assert np.isfinite(v).all() and t.max()<len(v) and t.min()>=0
    return v,w,uv,c,t


def octahedral(n):
    p=n/np.maximum(1.e-10,abs(n).sum(1,keepdims=True))
    v=np.where(p[:,2:]<0,(1.-abs(p[:,[1,0]]))*np.where(p[:,:2]<0,-1.,1.),p[:,:2])
    a,b=np.rint((v*.5+.5)*[63.,31.]).astype('i4').T
    return b*64+a


def skinning(v,w,ref,rotation,joints):
    # A weighted sum of rigid transforms avoids a per-bone vertex array.
    translations=joints-np.einsum('nij,nj->ni',rotation,ref)
    transform=np.concatenate([rotation,translations[:,:,None]],axis=2)
    affine=(w@transform.reshape(19,12)).reshape(-1,3,4)
    return np.einsum('nij,nj->ni',affine[:,:,:3],v)+affine[:,:,3]


def profile(folder,person,out):
    actor=Citizen(folder,person)
    m,j,sources=tracks(folder,actor)
    ref=actor.joints
    lods=[reduce(actor,i) for i in range(LEVELS)]
    merged=np.concatenate([g[0] for g in lods])
    w=np.concatenate([g[1] for g in lods])
    faces=[];offset=0
    for v,_,_,_,t in lods:
        faces.append(t+offset)
        offset+=len(v)
    faces=np.concatenate(faces)
    # Two reserved texels per frame hold animated pelvis & skull pivots.
    # They interpolate with the same tempo and blend as the geometry.
    rows=(len(merged)+2+WIDTH-1)//WIDTH
    face=CitizenFace(actor,merged,np.concatenate([g[3] for g in lods]),
                    np.concatenate([g[2] for g in lods]))
    torso=np.clip(w[:,2:9].sum(1)+w[:,12:16].sum(1),0.,1.)
    neck=np.clip(w[:,4]+.37*w[:,3],0.,1.)
    rig=np.rint(np.stack([torso,neck,np.clip(face.weight,0.,1.),np.zeros(len(w))],1)*255).astype('u1')
    tex=np.zeros((len(m),rows*WIDTH,4),dtype='<f2')
    ref0=3*STEPS
    base=skinning(merged,w,ref,m[ref0],j[ref0])
    fingers=Fingers(folder,actor,merged,w)
    fingers.apply(base,ref0,m[ref0])
    face.apply(base,ref0,m[ref0])
    base_norm=normals(base,faces)
    low=[]
    for step,(rot,loc) in enumerate(zip(m,j)):
        placed=skinning(merged,w,ref,rot,loc)
        fingers.apply(placed,step,rot)
        face.apply(placed,step,rot)
        # Avoid z-fighting between the soles and the stone seating.
        placed[:,2]=np.maximum(placed[:,2],.23)
        delta=placed-base
        assert np.isfinite(delta).all() and abs(delta).max()<213
        n=normals(placed,faces)
        tex[step,:len(merged),:3]=delta
        tex[step,:len(merged),3]=octahedral(n)
        tex[step,-2,:3]=loc[2]
        tex[step,-1,:3]=.23*loc[3]+.77*loc[4]
        tex[step,-2,3]=np.arctan2(rot[4,1,0],rot[4,0,0])
        tex[step,-1,3]=np.arcsin(np.clip(rot[4,2,0],-1.,1.))
        low.append(float(placed[:,2].max()))
    assert tex.shape[0]*rows<8192
    sizes=[len(g[4]) for g in lods]
    print(f'{person:02d} hair={CAST[person][0]} vertices={len(merged)} triangles={sizes} '
          f'height={min(low):.1f}..{max(low):.1f} cm',flush=True)
    out.write(struct.pack('<16sI8f',CAST[person][0].encode('ascii'),rows,*face.lids))
    start=0
    for v,weights,uv,c,t in lods:
        packed=np.empty(len(v),dtype=PACKED)
        packed['pos']=base[start:start+len(v)]
        packed['normal']=base_norm[start:start+len(v)]
        packed['uv']=uv
        packed['rig']=rig[start:start+len(v)]
        packed['weave']=np.stack([(v[:,1]+.38*v[:,0])/49.,(v[:,2]-v[:,0]*.22)/49.],1)
        ao=np.clip(.76+v[:,2,None]*.0019,.61,1.)
        packed['tint'][:,:3]=np.rint(np.clip(c[:,:3]*ao,0.,1.)**2.2*255.)
        packed['tint'][:,3]=np.rint(c[:,3])
        out.write(struct.pack('<II',len(v),t.size))
        packed.tofile(out)
        t[:,[0,2,1]].astype('<u4').tofile(out)
        start+=len(v)
    tex.tofile(out)
    return dict(person=person,hair=CAST[person][0],triangles=sizes,vertices=len(merged),
                movements=sources)


def run(folder,path):
    export_hair(folder)
    tmp=path.with_suffix('.tmp')
    log=[]
    with tmp.open('wb') as f:
        f.write(struct.pack('<4sHHHH',b'BCW4',len(CAST),LEVELS,len(MODES),STEPS))
        for i in range(len(CAST)):
            log.append(profile(folder,i,f))
    tmp.replace(path)
    (folder/'Cavea-Report.json').write_text(json.dumps(log,indent=2),encoding='utf-8')
    print('CITIZENS GENERATED',path.stat().st_size)


if __name__=='__main__':
    ap=ArgumentParser()
    ap.add_argument('folder',type=Path)
    ap.add_argument('--out',type=Path,default=FIELD/'Citizens.bin')
    args=ap.parse_args()
    run(args.folder,args.out)
