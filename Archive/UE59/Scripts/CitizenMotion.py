"""Map observed arm trajectories to individual adult spectators.

The tracks are used solely as motion sources. Body proportions, costume,
which side leads, expression and intensity are independent art direction.
"""
from functools import lru_cache
from pathlib import Path
import json
import numpy as np
from scipy.ndimage import gaussian_filter1d
from scipy.signal import find_peaks
from scipy.spatial.transform import Rotation, Slerp

from CitizenBody import BONES, fit, fade, unit
from Retarget import PARENT, heading, decode, vec, point_axis, norm

STEPS=24
MODES=('anticipate','cheer','protest','stand','clap','throw')
CLAPS=(143,423,576,841,530,149,959,785)
WAVES=(999,598,995,845,928,485)
SEATS=('13_04','13_06','14_30','14_31','22_21')
CALLS=('13_28','28_05','141_16','86_15')
WATCH=('14_29','18_08','22_03','14_30')
TAU=np.pi*2
TIMES=np.arange(STEPS)/STEPS


def frame(x,y):
    x=unit(np.asarray(x,dtype=float))
    z=unit(np.cross(x,y))
    return np.stack((x,np.cross(z,x),z),axis=-1)


def ik(first,second,goal,pole):
    a,b=norm(first),norm(second)
    d=np.clip(norm(goal),abs(a-b)+.02,a+b-.17)
    toward=unit(goal)
    radius=(d*d+a*a-b*b)/(2*d)
    side=pole-toward*pole.dot(toward)
    if norm(side)<.001:side=np.cross(toward,[1.,0.,0.])
    mid=toward*radius+unit(side)*np.sqrt(max(0.,a*a-radius*radius))
    return point_axis(first,mid),point_axis(second,toward*d-mid),mid,toward*d


def wrist_frame(aim,thumb,forearm,limit):
    # Keep thumb roll relative to the captured gesture while limiting
    # deviation at the wrist. Projecting the thumb directly back onto a
    # changed axis can flip the palm during the throw.
    target=unit(aim)
    axis=unit(forearm)
    cosine=np.clip(target@axis,-1.,1.)
    angle=np.arccos(cosine)
    basis=frame(target,thumb)
    if angle<=np.deg2rad(limit):return basis
    tangent=unit(target-axis*cosine)
    bend=np.deg2rad(limit)
    new=axis*np.cos(bend)+tangent*np.sin(bend)
    return point_axis(target,new)@basis


def sample(track,exact):
    t=np.clip(exact,0,len(track)-1.)
    low=np.floor(t).astype(int)
    return track[low]+(track[np.minimum(low+1,len(track)-1)]-track[low])*(t-low).reshape((-1,)+(1,)*(track.ndim-1))


def periodic(series):
    # Remove only a small displacement across the selected cycle's seam.
    correction=series[-1]-series[0]
    smooth=fade(.73,1.,np.linspace(0,1,len(series)))
    smooth=smooth.reshape((-1,)+(1,)*(series.ndim-1))
    return (series-correction*smooth)[:-1]


@lru_cache(maxsize=16)
def choreography(folder,index):
    tags=json.loads((folder/'choreo2.json').read_text())['records']
    record=next(r for r in tags if r['data_id']==index)
    code=record['labels'][0]
    assert code in (3,8,9)
    with np.load(folder/'choreo2.npz',allow_pickle=False) as archive:
        v=archive[str(index)][:,:,:3]*100
    right=v[:,9]-v[:,3]
    right[:,2]=0
    right=unit(gaussian_filter1d(right,1.7,axis=0))
    front=right[:,[1,0,2]]*[1,-1,0.]
    m=v-v[:,1:2]
    points=np.stack([(m*front[:,None]).sum(-1),(m*right[:,None]).sum(-1),m[:,:,2]],-1)
    assert np.isfinite(points).all()
    cycle=np.linspace(0.,1.,STEPS+1)
    points=gaussian_filter1d(points,.61,axis=0)
    if code==3:
        distance=norm(points[:,5]-points[:,11])
        peaks=find_peaks(distance,prominence=7,distance=7)[0]
        # Preserve the asymmetry between adjacent claps. The Kinect often
        # crosses the wrists when hands meet. Separate using the measured gap.
        assert len(peaks)>=3,index
        start=min(len(peaks)-3,max(0,len(peaks)//2-1))
        a,b=peaks[start],peaks[start+2]
        cursor=a+cycle*(b-a)
        clip=periodic(sample(points,cursor))
        dist=norm(clip[:,5]-clip[:,11])
        lo,hi=np.percentile(dist,[6,96])
        opening=np.clip((dist-lo)/(hi-lo),0.,1.)
        return clip,opening
    peak=points[:,11,2].argmax()
    start=max(0,min(len(points)-31,peak-15))
    # Match endpoint position and velocity on the recorded hand arc.
    best=(1.e9,start,min(len(points)-1,start+30))
    for a in range(0,len(points)-21):
        for b in range(a+21,min(a+63,len(points)-1)):
            if points[a:b,11,2].max()<27:continue
            end=norm(points[b,11]-points[a,11])
            change=norm((points[b+1,11]-points[b,11])-(points[a+1,11]-points[a,11]))
            score=end+.4*change-.28*np.ptp(points[a:b,11,1])
            if score<best[0]:best=(score,a,b)
    _,a,b=best
    return periodic(sample(points,a+(b-a)*cycle)),None


@lru_cache(maxsize=20)
def recorded(cache,name):
    p,r=decode((cache/(name+'.bvh')).read_text())
    yaw=heading(p)
    # Smooth heading before removing it. Preserve torso twist relative to
    # the pelvis and small differences between the two shoulders.
    undo=Rotation.from_euler('z',-gaussian_filter1d(yaw,5.)[:,None]).as_matrix()
    def transform(delta):return vec(undo,delta)
    spine=transform(p['Neck1']-p['Hips'])
    axis=np.stack([np.arctan2(spine[:,0],spine[:,2]),
                   np.arctan2(spine[:,1],spine[:,2])],1)
    across=transform(p['RightArm']-p['LeftArm'])
    tilt=np.arctan2(-across[:,0],across[:,1])
    rotations=Rotation.from_euler('zyx',np.stack([tilt,axis[:,0],-axis[:,1]],1))
    orientation=Slerp(np.arange(len(tilt)),rotations)
    segments=[]
    for side in ('Right','Left'):
        root=p[side+'Arm']
        for joint in ('ForeArm','Hand'):
            segments.append(transform(p[side+joint]-root))
    limbs=np.stack(segments,1)
    length=np.median(norm(limbs[:,0])+norm(limbs[:,1]-limbs[:,0]))
    hips=p['Hips'][:,2]
    return hips,gaussian_filter1d(limbs/length,2.1,axis=0),orientation


def clip(cache,name,person,seated,mode):
    hips,limbs,orientation=recorded(cache,name)
    if seated:
        valid=hips<hips.min()+1.25
    else:
        valid=hips>np.quantile(hips,.77)-1.22
    limits=np.flatnonzero(np.diff(np.r_[False,valid,False].astype(int))).reshape(-1,2)
    choices=[r for r in limits if r[1]-r[0]>=135]
    if not len(choices):choices=sorted(limits,key=lambda r:r[0]-r[1])[:1]
    a,b=choices[(person//2)%len(choices)]
    slack=max(0,b-a-238)
    if mode==2:
        high=np.argmax(limbs[a:b,[1,3],2].max(1))
        a+=min(slack,max(0,high-110))
    else:a+=int(slack*((person*.387)%1.))
    b=min(a+237,b-1)
    frames=a+(b-a)*(.5-.5*np.cos(TIMES*TAU))
    rot=orientation(frames).as_rotvec()
    # Keep the gaze within the arena even when the captured actor turned.
    rot=np.clip(rot,[-.23,-.21,-.56],[.23,.47,.56])
    return (gaussian_filter1d(sample(limbs,frames),1.8 if mode==2 else 1.04,axis=0,mode="wrap"),
            gaussian_filter1d(rot,.79,axis=0,mode="wrap"))


@lru_cache(maxsize=12)
def hand_basis(folder,person):
    q,parts,j,*_=fit(folder,person)
    weights=json.loads((folder/'weights.game_engine.json').read_text())['weights']
    def center(bone):
        data=np.array(weights[bone])
        return np.average(q[data[:,0].astype(int)],weights=data[:,1],axis=0)
    return {a:frame(center('middle_03_'+s)-j[a+2],center('thumb_03_'+s)-j[a+2])
            for a,s in ((6,'r'),(13,'l'))}


def tracks(folder,body):
    """Return global rotations, joint locations and capture provenance."""
    ref=body.joints
    p=body.profile
    hand=hand_basis(folder,p)
    # Measure each palm in its contact orientation after retargeting. Both
    # arms solve toward a shared plane with 1.5 mm clearance.
    pad={}
    for a,s,part in zip((6,13),(1.,-1.),[v for v in body.items if v[0]=='arm']):
        _,pos,_,weights,*_=part
        palms=pos[weights[:,a+2]>.95]-ref[a+2]
        align=frame([.51,-s*.046,.87],[-.9,0.,.51])@hand[a].T
        pad[a]=np.max(-s*(palms@align.T)[:,1])+.075
    clap_id=CLAPS[(p*3)%len(CLAPS)]
    wave_id=WAVES[p%len(WAVES)]
    clap,opening=choreography(folder,clap_id)
    wave,_=choreography(folder,wave_id)
    cache=folder.parent/'cmu'
    trajectory=[]
    provenance=[]
    for mode,name in enumerate(MODES):
        seated=mode in (0,4)
        source=(SEATS[p%len(SEATS)] if seated else
                CALLS[p%len(CALLS)] if mode==2 else WATCH[p%len(WATCH)])
        arms,spine=clip(cache,source,p,seated,mode)
        provenance.append((name,source,clap_id if mode==4 or (mode==1 and p%3==0)
                           else wave_id if mode==1 else -1))
        for k,t in enumerate(TIMES):
            m=np.repeat(np.eye(3)[None],19,0)
            ph=TAU*(t+p*.291)
            sway,beat=np.sin(ph),np.cos(ph)
            pelvis=np.zeros(3)
            if seated:
                # Front edge of seat at -22 cm, height 46. Loading the
                # sit bones leaves clearance for robe and thigh thickness.
                pelvis[:]=[-32.+2.1*sway,1.6*beat,55.3-ref[1,2]+.43*sway]
                lean=spine[k]*[.78,.86,.62]+[.016*beat,.02,.017*sway]
            else:
                pelvis[:]=[.48*beat,1.2*sway,.3*beat-.71]
                lean=spine[k]*[.55,.46,.76]+[.015*beat,.018,.022*sway]
                if mode==1:
                    lean[1]=-.043+.056*beat
                    pelvis[2]+=.77*(1+sway)
                if mode==2:lean[1]+=.096
                if mode==5:lean[1]=.08+.16*sway
            m[2]=Rotation.from_rotvec(lean).as_matrix()
            # Gaze toward the sand with small independent turns.
            head=lean*[.19,.11,.52]+np.array([.02*beat,.11+.033*sway,.116*sway])
            m[3]=Rotation.from_rotvec((head+lean)*.5).as_matrix()
            m[4]=Rotation.from_rotvec(head).as_matrix()
            m[[5,12]]=m[2]
            j=ref.copy()
            j[0]=pelvis
            for i in (1,2,3,4,5,6,12,13,9,16):
                parent=PARENT[i]
                j[i]=j[parent]+m[parent]@(ref[i]-ref[parent])
            # Solve the two leg chains against fixed soles, including on
            # bodies whose source ankle spacing is wider than their hips.
            for a,s in ((9,1.),(16,-1.)):
                goal=ref[a+2]+[5.+p%3 if seated else 0,s*(p%3-1)*1.15,0.]
                if seated:
                    goal[0]+=s*(5 if p%2 else -2)
                    goal[1]=s*(14.+p%5)
                m[a],m[a+1],u,v=ik(ref[a+1]-ref[a],ref[a+2]-ref[a+1],goal-j[a],
                                    np.array([1.,s*(.24 if seated else .13),.75 if seated else .03]))
                j[a+1],j[a+2]=j[a]+u,j[a]+v
            for z,(a,s) in enumerate(((6,1.),(13,-1.))):
                shoulder=j[a]
                reach=norm(ref[a+1]-ref[a])+norm(ref[a+2]-ref[a+1])
                elbow=arms[k,z*2]*reach
                trace=arms[k,z*2+1]*reach
                pole=unit(elbow)+np.array([-.22,.62*s,-.76])
                thumb=np.array([-.25,-s*.77,.36])
                aim=np.array([1.,-.11*s,-.25])
                if seated:
                    # Keep both hands folded on the lap, separated by a
                    # small gap. Let the original capture lead the wrists.
                    goal=shoulder+trace
                    knee=j[10 if s==1 else 17]
                    target=knee+[-7.,-s*2.3,13.8]
                    goal=target+.31*(goal-target)
                    goal[1]=s*np.clip(s*goal[1],9.1,23.)
                    goal[2]=max(knee[2]+9.6,goal[2])
                    thumb=np.array([0.,-s,0.])
                else:
                    goal=shoulder+trace
                    goal[1]=s*np.clip(s*goal[1],15.,27.)
                    goal[0]=np.clip(goal[0],4.,35.)
                    aim=unit([.52,-s*.16,-1.])
                    thumb=np.array([1.,-.24*s,.41])
                if mode==4 or (mode==1 and p%3==0):
                    center=clap[k,[5,11]].mean(0)
                    delta=center-clap[:,[5,11]].mean((0,1))
                    pivot=(j[6]+j[13])*.5
                    x=pivot[0]+reach*(.641+(p%4)*.021)+np.clip(delta[0]*.48,-3,3)
                    height=pivot[2]+(p%3)*5-9.+delta[2]*.59
                    # Wrist separation is calibrated after the fingers have
                    # been oriented. No inverse distance at a hand crossing.
                    gap=pad[a]+opening[k]*(8.5+1.8*(p%5))
                    goal=np.array([x,pivot[1]+delta[1]*.34+s*gap,height])
                    elbow=clap[k,10 if s==1 else 4]
                    pole=unit(elbow-[0.,s*17.,0.])+[-.26,s*.76,-.65]
                    aim=unit([.51,-s*.046,.87])
                    thumb=np.array([-.9,0.,.51])
                elif mode==1 and (p%4==2 or (s==1)==(p%2==0)):
                    recorded=wave[(k+(0 if s>0 else 4))%STEPS]
                    offset=recorded[11]-recorded[9]
                    lateral=offset[1]-np.mean(wave[:,11,1]-wave[:,9,1])
                    height=np.clip(offset[2]*.68+21.,23.,reach-.8)
                    goal=shoulder+[12.+offset[0]*.43,s*(lateral*.47+4.),height]
                    pole=unit((recorded[10]-recorded[9])*[1.,s,1.])+[-.62,s*.65,.11]
                    aim=unit([.21,s*lateral*.014,.96])
                    thumb=np.array([0.,s,0.])
                elif mode==2:
                    # A call, a forward protest or a thumb turned down.
                    aim=np.array([.53,s*.07,-.88])
                    if s==(1 if p%2 else -1) or p%4==1:
                        goal=shoulder+trace
                        goal[0]=np.clip(goal[0]+16,32.,54.)
                        goal[1]=s*np.clip(abs(goal[1]),10.,30.)
                        goal[2]=np.clip(goal[2]+15.,shoulder[2]-18.,shoulder[2]+25.)
                        thumb=np.array([-.16,-s*.9,-.52])
                        aim=unit([.92,-s*.06,.13+beat*.42])
                    else:
                        goal=shoulder+[22.,-s*6.,-31.]
                elif mode==5 and s>0:
                    # The throw is synchronized by the local flower cue.
                    power=fade(.04,.52,t)-fade(.58,.99,t)
                    release=fade(.15,.49,t)
                    goal=shoulder+[17.+power*(release*43.-16.),s*(6.-12.*power),-26.+power*(79.-33.*release)]
                    pole=np.array([-.63,1.,.07])
                    aim=unit([.65+release*.73,.07,-.54+power*1.4])
                    thumb=np.array([.1,-s,.31])
                m[a],m[a+1],u,v=ik(ref[a+1]-ref[a],ref[a+2]-ref[a+1],goal-shoulder,pole)
                j[a+1],j[a+2]=shoulder+u,shoulder+v
                clapping=mode==4 or (mode==1 and p%3==0)
                if clapping:
                    m[a+2]=frame(aim,thumb)@hand[a].T
                else:
                    limit=(27.,33.,24.,27.,35.,35.)[mode]
                    m[a+2]=wrist_frame(aim,thumb,v-u,limit)@hand[a].T
            assert np.isfinite(j).all()
            trajectory.append((m,j))
    matrices,positions=map(np.array,zip(*trajectory))
    return matrices,positions,provenance
