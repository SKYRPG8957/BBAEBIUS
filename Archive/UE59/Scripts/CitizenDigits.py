"""Bake finger flexion onto each profile using the MPFB game rig.

All 30 phalanges are evaluated here. No finger transforms are required during
the game, even in the nearest row. The two applause clips retain the exact
contact shape used to position the wrists in CitizenMotion.
"""
import json
import numpy as np
from scipy.spatial import cKDTree
from scipy.spatial.transform import Rotation
from CitizenBody import fit, fade, unit
from CitizenMotion import hand_basis, STEPS, TAU


class Fingers:
    def __init__(self,folder,actor,rest,weights):
        p=actor.profile
        q,parts,j,w,*_=fit(folder,p)
        rig=json.loads((folder/'rig.game_engine.json').read_text())
        groups=json.loads((folder/'weights.game_engine.json').read_text())['weights']
        axes=hand_basis(folder,p)
        self.sets=[]
        self.person=p
        for a,side,sign in ((6,'r',1.),(13,'l',-1.)):
            b=a+2
            ids=np.flatnonzero(weights[:,b]>.42)
            source=np.flatnonzero(w[:,b]>.31)
            distance,near=cKDTree(q[source]).query(rest[ids],k=3)
            blend=1./np.maximum(.0001,distance)**2
            blend/=blend.sum(1,keepdims=True)
            palm=axes[a]
            forward,radial,normal=palm.T
            # Curl around a line through the four proximal finger joints.
            origin=lambda n:q[np.unique(parts[rig[n]['head']['cube_name']])].mean(0)
            hinge=unit(origin('index_01_'+side)-origin('pinky_01_'+side))
            across=unit(np.cross(forward,hinge))*sign
            poses=[]
            for preset in ('ease','grip','point'):
                offsets=np.zeros_like(q)
                for n,finger in enumerate(('index','middle','ring','pinky','thumb')):
                    mat=np.eye(3)
                    offset=np.zeros(3)
                    if preset=='ease':
                        curl=(.28,.33,.41,.51,.3)[n]
                    elif preset=='grip':
                        curl=(.87,.92,.97,.98,.91)[n]
                    else:
                        curl=(.056,.82,.92,.91,.77)[n]
                    # The base model already carries a little flexion.
                    for k in range(3):
                        key=f'{finger}_0{k+1}_{side}'
                        root=origin(key)
                        if n==4:
                            tilt=(-28.,-13.,-12.)[k]*curl
                            oppose=(-17.,-29.,-38.)[k]*curl
                            vector=radial*sign*tilt+normal*oppose
                            if not k:vector+=forward*sign*18.*curl
                        else:
                            tilt=(-53.,-69.,-38.)[k]*curl
                            close=(11.,2.,-6.,-12.)[n]*curl if k==0 else 0.
                            vector=hinge*sign*tilt-across*sign*close
                        r=Rotation.from_rotvec(np.deg2rad(vector)).as_matrix()
                        offset+=mat@(root-r@root)
                        mat=mat@r
                        data=np.asarray(groups[key])
                        src=data[:,0].astype(int)
                        offsets[src]+=(q[src]@(mat-np.eye(3)).T+offset)*data[:,1,None]
                delta=(offsets[source[near]]*blend[:,:,None]).sum(1)
                assert np.max(np.linalg.norm(delta,axis=1))<18.
                poses.append(delta)
            self.sets.append((b,ids,poses,sign))

    def apply(self,points,step,rot):
        mode,k=divmod(step,STEPS)
        p=self.person
        if mode==4 or (mode==1 and p%3==0):return
        t=k/STEPS
        for b,ids,(rest,fist,point),s in self.sets:
            beat=.5+.5*np.cos(TAU*(t+.291*p+.079*s))
            if mode==2 and (s==(1 if p%2 else -1) or p%4==1):
                # A leading index, a fist pump, or an open protesting hand.
                target=(point,fist,rest*.16)[(p+int(s>0))%3]
                amount=.57+.4*beat
                flex=rest*(1.-amount)+target*amount
            elif mode==5 and s>0:
                held=1.-fade(.302,.466,t)+fade(.78,.999,t)
                flex=fist*.71*held+rest*(1.-held)*.13
            elif mode==1 and (p%4==2 or (s==1)==(p%2==0)):
                flex=rest*(.045+.31*beat)
            elif mode==0:
                flex=rest*(.61+.28*beat)
            else:
                flex=rest*(.82+.24*beat)
            points[ids]+=flex@rot[b].T

