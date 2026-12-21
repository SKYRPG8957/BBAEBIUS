"""Offline geometric checks on the same 12 profiles used by CitizenBake."""
from argparse import ArgumentParser
import os
from pathlib import Path
import sys

os.environ['OPENBLAS_NUM_THREADS']='1'
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Scripts'))
import numpy as np
from scipy.spatial.transform import Rotation
from CitizenBody import CAST, Citizen, unit
from CitizenMotion import STEPS, tracks, hand_basis, MODES
from CitizenDigits import Fingers


def check(folder,p):
    b=Citizen(folder,p)
    m,j,sources=tracks(folder,b)
    count=STEPS*len(MODES)
    assert m.shape==(count,19,3,3) and np.isfinite(m).all()
    assert np.allclose(np.linalg.det(m),1.)
    assert len(sources)==len(MODES)
    hair=next(v for name,v,*_ in b.items if name=='hair')
    x,y,z=(hair-b.eye_center).T
    assert not np.any((abs(y)<5.5)&(x>0)&(z<2.12)&(z>-3.)),p
    arms=[part for part in b.items if part[0]=='arm']
    rest=np.concatenate([part[1] for part in arms])
    weights=np.concatenate([part[3] for part in arms])
    fingers=Fingers(folder,b,rest,weights)
    contact=[]
    turns=[];bends=[]
    for a,(_,v,_,w,*_) in zip((6,13),arms):
        h=a+2
        axis=unit(j[:,h]-j[:,a+1])
        aim=m[:,h]@hand_basis(folder,p)[a][:,0]
        bend=np.rad2deg(np.arccos(np.clip((axis*aim).sum(1),-1.,1.)))
        high=bend.reshape(-1,STEPS).max(1)
        assert np.all(high<=[27.1,54.1,24.1,27.1,54.1,35.1]),(p,high)
        bends.append(high)
        rot=m[:,h].reshape(-1,STEPS,3,3)
        step=rot@np.roll(rot,1,1).transpose(0,1,3,2)
        turns.append(np.rad2deg(Rotation.from_matrix(step.reshape(-1,3,3)).magnitude()).max())
        hand=v[w[:,h]>.95]-b.joints[h]
        contact.append(hand@m[:,h].transpose(0,2,1)+j[:,h,None])
    assert max(turns)<22.,(p,turns)
    clearance=(contact[0][:,:,1].min(1)-contact[1][:,:,1].max(1)).reshape(-1,STEPS)
    for index in (4,1) if p%3==0 else (4,):
        minimum=clearance[index].min()
        assert .145<minimum<.155,(p,index,minimum)
        assert clearance[index].max()>9.
        delta=np.zeros_like(rest)
        fingers.apply(delta,index*STEPS,m[index*STEPS])
        assert np.all(delta==0.)
    delta=np.zeros_like(rest)
    fingers.apply(delta,2*STEPS,m[2*STEPS])
    assert np.max(np.linalg.norm(delta,axis=1))>1.
    assert not np.any(delta[weights[:,[8,15]].sum(1)<.35])
    return np.max(bends,0),max(turns),clearance[4].min()


if __name__=='__main__':
    parser=ArgumentParser()
    parser.add_argument('folder',type=Path)
    args=parser.parse_args()
    stats=[check(args.folder,p) for p in range(len(CAST))]
    print(f'{len(CAST)} profiles, {len(MODES)*STEPS*len(CAST)} frames, fringe clear, grip articulated')
    print('Max wrist bends in degrees',np.round(np.max([s[0] for s in stats],0),1),
          'max turn',round(max(s[1] for s in stats),1),
          'min clap clearance in mm',round(min(s[2] for s in stats)*10,2))

