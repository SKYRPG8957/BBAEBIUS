"""Fit jaw, cheek and eyelid movement to each of the 12 audience portraits."""
import numpy as np
from CitizenBody import portraits, fade, SKIN
from CitizenMotion import STEPS


class CitizenFace:
    def __init__(self,actor,v,c,uv):
        markers=portraits()[actor.profile]
        eligible=(c[:,3]>SKIN+12)&(v[:,2]>actor.joints[3,2]-2.)
        self.index=np.flatnonzero(eligible)
        face=uv[self.index].copy()
        face[:,0]-=actor.profile//6
        world=v[self.index]-actor.eye_center
        x,y,z=world.T
        scale=np.array([np.polyfit(markers[:,k],markers[:,k+2],1)[0] for k in (1,2)])
        # Fit to the observed lip opening, so a large smile can relax
        # without taking the cheeks, nose and upper teeth along with it.
        line=markers[13,3:]
        tongue=markers[14,3:]
        width=max(1.9,.5*abs(markers[291,1]-markers[61,1]))
        self.aperture=np.clip((line[1]-tongue[1])/scale[1],0.,3.65)
        lateral,up=((face-line)/scale).T
        front=fade(-4.4,.34,x)
        self.chin=fade(.35,-max(.75,self.aperture*1.43),up)*fade(width+3.7,width-1.,abs(lateral))*front
        self.corner=np.exp(-((abs(lateral)-width)**2+.63*up**2)/3.)*front
        self.side=np.sign(y)
        self.brow=fade(.24,1.63,z)*fade(4.71,2.21,z)*fade(6.4,4.16,abs(y))*front
        self.lids=[]
        self.weight=np.zeros(len(v))
        for outer,inner,top,bottom in [(33,133,159,145),(263,362,386,374)]:
            center=(markers[top,3:]+markers[bottom,3:])*.5
            half=np.array([abs(markers[outer,3]-markers[inner,3])*.54,
                           max(.0051,abs(markers[top,4]-markers[bottom,4])*.59)])
            self.lids.extend([*center,*half])
            u,vv=((face-center)/half).T
            self.weight[self.index]+=front*np.exp(-u**2*1.3-(vv+.69)**2*.48)

    def apply(self,placed,frame,rot):
        action=frame//STEPS
        phase=2*np.pi*(frame%STEPS)/STEPS
        # Asynchronous breaths, a held shout, two syllables of a jeer,
        # then articulation on top of the applause and flower throw.
        call=(.055+.046*np.sin(phase),.81+.18*np.sin(phase*2),
              .58+.33*np.cos(phase*2+.21),.08+.049*np.cos(phase),
              .37+.15*np.cos(phase),.41+.29*np.sin(phase))[action]
        delta=call*(.96+.13*self.aperture)-.47*self.aperture
        grin=(.02,.26,-.17,.04,.18,.11)[action]
        jaw=self.chin*delta
        corner=self.corner*grin
        flex=np.stack([-.19*jaw-.11*corner,self.side*corner,
                       -jaw+corner+(.59 if action!=2 else -.68)*call*self.brow],1)
        placed[self.index]+=flex@rot[4].T
