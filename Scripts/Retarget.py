"""Retarget selected CMU/Cgspeed recordings to the user's 65-bone performer.

The archive cache lives outside the project. The cooked package only needs
converted game poses in Content/Field/Movement.bin. See Docs/FieldHandoff.md.
"""
import argparse
from io import BytesIO
import hashlib
import json
from pathlib import Path
import struct
from urllib.request import urlopen
import zipfile
import numpy as np
from scipy.spatial.transform import Rotation
from scipy.ndimage import gaussian_filter1d

TARGET = Path(__file__).resolve().parents[1]/'Content/Field/Movement.bin'
INDEX = json.loads(Path(__file__).with_name('CMUTakes.json').read_text())
URL = 'https://raw.githubusercontent.com/Shriinivas/cmubvh/' + INDEX['revision'] + '/'
AXIS = np.array([[0.,0.,1.],[-1.,0.,0.],[0.,1.,0.]])
# Parent indices, coordinates in centimetres from the composed reference pose.
PARENT = [0,0,1,2,3,2,5,6,7,1,9,10,2,12,13,14,1,16,17]
REF = np.array([
    [0,0,0],[0,0,88.2],[0,0,105.6],[0,0,141.2],[0,0,154.8],
    [2.1,3.2,139.2],[.4,23.9,134.9],[-3.3,32.1,105.2],[8.9,34.3,76.1],
    [-.4,14.3,86.6],[3.4,14.3,48.7],[0,14.3,11.2],
    [2.1,-3.2,139.2],[.4,-23.9,134.9],[-3.3,-32.1,105.2],[8.9,-34.3,76.1],
    [-.4,-14.3,86.6],[3.4,-14.3,48.7],[0,-14.3,11.2]])
BONES = ['Root','Hips','Spine','Neck1','Head','RightShoulder','RightArm',
         'RightForeArm','RightHand','RightUpLeg','RightLeg','RightFoot',
         'LeftShoulder','LeftArm','LeftForeArm','LeftHand','LeftUpLeg','LeftLeg','LeftFoot']


def take(folder,name,online=False):
    src = next(p for p in INDEX['files'] if p.endswith('/'+name+'.zip'))
    file = folder/(name+'.bvh')
    if not file.is_file() and online:
        with urlopen(URL+src, timeout=45) as response, zipfile.ZipFile(BytesIO(response.read())) as z:
            data = z.read(next(n for n in z.namelist() if n.lower().endswith('.bvh')))
        if hashlib.sha256(data).hexdigest() != INDEX['files'][src]:
            raise ValueError('Download failed digest check for '+name)
        folder.mkdir(parents=True,exist_ok=True)
        file.write_bytes(data)
    data = file.read_bytes()
    if hashlib.sha256(data).hexdigest() != INDEX['files'][src]:
        raise ValueError('Unexpected BVH for '+name)
    return decode(data.decode('ascii'))


def transpose(m):
    return m.swapaxes(-1,-2)


def vec(m,v):
    return (m @ np.asarray(v)[...,None])[...,0]


def norm(v):
    return np.linalg.norm(v,axis=-1)


def unit(v):
    return v/np.maximum(norm(v)[...,None],1.e-10)


def decode(bvh):
    header,body = bvh.split('MOTION')
    lines = body.strip().splitlines()
    assert abs(float(lines[1].split(':')[1])-1/120)<1e-6
    tracks = np.loadtxt(lines[2:])
    pos,ori,stack = {},{},[]
    channel = 0
    joint = None
    for line in header.splitlines():
        s = line.strip().split()
        if not s:
            continue
        if s[0] in ['JOINT','ROOT','End']:
            joint = None if s[0]=='End' else s[1]
        if s[0]=='{':
            stack.append(joint)
        if s[0]=='}':
            stack.pop()
        if s[0]=='OFFSET':
            offset = np.array(s[1:],dtype=float)
        if s[0]=='CHANNELS':
            assert s[-3:]==['Zrotation','Yrotation','Xrotation']
            if int(s[1])==6:
                pos[joint] = tracks[:,:3]
                channel = 3
                base = np.eye(3)
            else:
                parent = stack[-2]
                base = ori[parent]
                pos[joint] = pos[parent]+vec(base,offset)
            rotation = Rotation.from_euler('ZYX',tracks[:,channel:channel+3],degrees=True)
            ori[joint] = base @ rotation.as_matrix()
            channel += 3
    assert channel==tracks.shape[1] and len(tracks)==int(lines[0].split(':')[1])
    pos = {k:vec(AXIS,v) for k,v in pos.items()}
    ori = {k:AXIS @ v @ AXIS.T for k,v in ori.items()}
    return pos,ori


def heading(p):
    across = p['RightUpLeg']-p['LeftUpLeg']
    return np.unwrap(np.arctan2(-across[:,0],across[:,1]))


def point_axis(a,b):
    # Rodrigues' shortest rotation. The axes are T pose segments or nonparallel
    # reference bones. A degenerate antiparallel case indicates a faulty mapping.
    a,b = unit(a),unit(b)
    w = np.cross(a,b)
    dot = (a*b).sum(axis=-1)
    if dot.min()<-.99999:
        raise ValueError('Indeterminate twist')
    return Rotation.from_quat(np.concatenate([w,(1+dot)[...,None]],axis=-1)).as_matrix()



def frames(p, r, start, end, yaw, step=2, walking=False):
    ids = np.arange(start,end+1,step)
    if np.ndim(yaw):
        yaw = yaw[ids]
    remove = Rotation.from_euler('z',-yaw).as_matrix()
    global_rot = np.empty((len(ids),19,3,3))
    global_rot[:,0] = np.eye(3)
    # Joints share the rest basis in Littoral41. Rotate an arm into the correct
    # side of the BVH T pose, then apply capture deltas including axial twist.
    for i,key in enumerate(BONES[1:],1):
        follow = r[key][ids] @ r[key][0].T
        pre = np.eye(3)
        if i in [6,7,9,10,13,14,16,17]:
            child = BONES[i+1]
            pre = point_axis(REF[i+1]-REF[i],p[child][0]-p[key][0])
        if i in [8,15]:
            pre = point_axis([0,0,-1],p[key][0]-p[BONES[i-1]][0])
        global_rot[:,i] = remove @ follow @ pre
    # Weight-bearing foot orientation in the source frames can include a
    # permanent rest tilt. Use a plane defined by the measured toe direction.
    for i,name in ((11,'Right'),(18,'Left')):
        toe = unit(vec(remove,p[name+'ToeBase'][ids]-p[name+'Foot'][ids]))
        correction = point_axis(vec(global_rot[:,i],[16,0,-6]),toe)
        global_rot[:,i] = correction @ global_rot[:,i]
    local_rot = transpose(global_rot[:,PARENT]) @ global_rot
    # Mild subframe denoising in quaternion space, including sign continuity.
    quats = Rotation.from_matrix(local_rot[:,1:].reshape(-1,3,3)).as_quat().reshape(len(ids),18,4)
    signs = np.where(np.sum(quats[1:]*quats[:-1],axis=2)<0,-1.,1.).cumprod(axis=0)
    quats[1:] *= signs[...,None]
    quats = unit(gaussian_filter1d(quats,1.,axis=0,mode='nearest'))
    global_rot[:,1:] = Rotation.from_quat(quats.reshape(-1,4)).as_matrix().reshape(-1,18,3,3)
    xyz = np.zeros((len(ids),19,3))
    for i in range(1,19):
        if i>1:
            xyz[:,i] = xyz[:,PARENT[i]] + vec(global_rot[:,PARENT[i]],REF[i]-REF[PARENT[i]])
        global_rot[:,i] = global_rot[:,PARENT[i]] @ global_rot[:,i]
    contact = {1:15.,2:16.,3:12.,4:12.,6:9.,9:9.,10:6.,13:9.,16:9.,17:6.}
    bounds = [xyz[:,bone,2]-radius for bone,radius in contact.items()]
    for i in [11,18]:
        for sole in ([-5,0,-10.9],[17,0,-10.9],[10,0,-1],[0,0,0]):
            bounds.append((xyz[:,i]+vec(global_rot[:,i],sole))[:,2]-1.)
    floor = np.min(bounds,axis=0)
    root = np.zeros((len(ids),3))
    root[:,2] = -gaussian_filter1d(floor,1.25)
    if walking:
        motion = p['Hips'][ids]
        noise = motion-gaussian_filter1d(motion,18,axis=0,mode='nearest')
        root[:,:2] = (vec(remove,noise)*5.3)[:,:2]
    placed = xyz+root[:,None,:]
    for shoulder in (6,13):
        project_arm(placed, global_rot, shoulder)
    local = transpose(global_rot[:,PARENT]) @ global_rot
    quats = Rotation.from_matrix(local[:,1:].reshape(-1,3,3)).as_quat().reshape(len(ids),18,4)
    return root, quats, placed


def project_arm(placed, global_rot, i):
    # Keep the skeleton on the plane even if target forearms are longer than
    # the recorded performer's. Solve two rigid links, with an elbow floor.
    a,b,c = (placed[:,j].copy() for j in (i,i+1,i+2))
    A,B = norm(b-a),norm(c-b)
    d = c.copy()
    d[:,2] = np.maximum(7.,c[:,2])
    direction = unit(d-a)
    length = np.clip(norm(d-a),np.abs(A-B)+.001,A+B-.001)
    x = (length**2+A**2-B**2)/(2*length)
    pivot = a + direction*x[:,None]
    bend = unit((b-a)-direction*((b-a)*direction).sum(axis=-1)[:,None])
    radius = np.sqrt(np.maximum(A**2-x**2,0))
    up = unit(np.array([0,0,1.])-direction*direction[:,2,None])
    theta = np.arccos(np.clip((bend*up).sum(axis=1),-1,1))
    max_ang = np.arccos(np.clip((5.8-pivot[:,2])/np.maximum(1e-6,radius*up[:,2]),-1,1))
    tangent = unit(np.cross(up,direction))
    side = np.where((tangent*bend).sum(axis=1)<0,-1.,1.)
    elbow = up*np.cos(max_ang)[:,None]+tangent*(side*np.sin(max_ang))[:,None]
    bend = np.where((theta>max_ang)[:,None],elbow,bend)
    fixed_b = pivot+bend*radius[:,None]
    fixed_c = a+direction*length[:,None]
    for j,old,new in [(i,b-a,fixed_b-a),(i+1,c-b,fixed_c-fixed_b)]:
        global_rot[:,j] = point_axis(old,new) @ global_rot[:,j]
    placed[:,i+1] = fixed_b
    placed[:,i+2] = fixed_c


def view(folder, spec):
    # Diagnostic projection of the retargeted bone positions in two views.
    from PIL import Image, ImageDraw
    canvas = Image.new('RGB',(1520,188*len(spec)),(239,237,232))
    draw = ImageDraw.Draw(canvas)
    for row,(name,start,end) in enumerate(spec):
        pos,ori = take(folder,name)
        h = heading(pos)
        angle = np.median(h[-85:]) if name.startswith('140') else np.median(h[start:end])
        root,q,body = frames(pos,ori,start,end,angle,2)
        for n,k in enumerate(np.linspace(0,len(body)-1,8,dtype=int)):
            x = n*190+96
            y = row*188+168
            draw.text((x-89,y-164),name+'   '+str(k*2+start),fill=(39,53,69))
            draw.line((x-93,y,x+93,y),fill=(167,161,150))
            points = body[k]
            def project(p):
                return (x+.77*(.86*p[0]-.49*p[1]), y-.77*(p[2]-.08*p[0]-.14*p[1]))
            for i in list(range(12,19))+[2,3,4]+list(range(5,12)):
                color = (194,79,40) if 5<=i<12 else (24,102,139) if i>=12 else (44,52,73)
                draw.line([project(points[PARENT[i]]),project(points[i])], fill=color,width=5 if i<5 else 3)
                u,v = project(points[i])
                radius = 8 if i==4 else 2.6
                draw.ellipse((u-radius,v-radius,u+radius,v+radius),fill=color)
    canvas.save(folder/'poses.jpg',quality=94)



# Identifiers match ECapture in Recorded.h. Frame zero is a conversion T pose.
CLIPS = [
    ('140_01',158,588,'rise'),('140_02',200,682,'rise'),
    ('140_03',175,770,'rise'),('140_04',145,872,'rise'),
    ('140_08',175,678,'rise'),('140_09',168,596,'rise'),
    ('139_19',240,400,'walk'),('105_16',360,488,'walk'),
    ('139_22',293,475,'walk'),('02_03',5,95,'walk'),
    ('02_08',180,288,'strike'),('02_08',321,433,'strike'),
    ('02_08',774,904,'strike'),('02_07',99,203,'strike'),
    ('02_09',179,291,'strike'),('02_05',81,243,'strike'),
    ('18_10',50,1674,'gesture'),('18_11',67,1765,'gesture'),
    ('13_27',144,2400,'gesture'),('13_05',49,2019,'gesture'),
    ('140_06',134,1902,'gesture'),
]


def build(cache,online=False):
    output = bytearray(struct.pack('<4sHH',b'BMC1',len(CLIPS),18))
    for n,(name,first,last,kind) in enumerate(CLIPS):
        p,r = take(cache,name,online)
        h = heading(p)
        if kind=='rise':
            yaw = np.median(h[-65:])
        elif kind=='walk':
            yaw = gaussian_filter1d(h,21)
        else:
            yaw = np.median(h[first:last])
        step = 4 if kind=='gesture' else 2
        root,q,xyz = frames(p,r,first,last,yaw,step,kind=='walk')
        if kind=='walk':
            # Close the cycle gradually across the double support region.
            sign = np.where((q[-1]*q[0]).sum(axis=-1,keepdims=True)<0,-1,1)
            shared = unit(q[0]+sign*q[-1])
            shared_root = (root[0]+root[-1])*.5
            for j,w in enumerate(np.linspace(1.,0.,7)):
                for ix in [j,-1-j]:
                    direction = np.where((shared*q[ix]).sum(axis=-1,keepdims=True)<0,-1,1)
                    q[ix] = unit(q[ix]*(1-w)+w*direction*shared)
                    root[ix] += (shared_root-root[ix])*w
        assert np.isfinite(q).all() and np.isfinite(root).all()
        assert np.max(abs(root))<200 and np.min(root[:,2])>=12.
        assert np.max(abs(norm(q)-1.))<1.e-5
        # 0.01 cm pelvis coordinates and signed normalized local quaternions.
        packed = np.column_stack([root*100,q.reshape(len(q),72)*32767])
        output += struct.pack('<HH',len(q),120//step)
        output += np.rint(packed).astype('<i2').tobytes()
        print('%02d %s %4d   pelvis %2.0f..%3.0f   floor hand %4.1f'%(n,name,len(q),
              root[:,2].min(),root[:,2].max(),xyz[:,[8,15],2].min()))
    TARGET.parent.mkdir(parents=True,exist_ok=True)
    TARGET.write_bytes(output)
    print(len(output),hashlib.sha256(output).hexdigest())


if __name__=='__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('cache',type=Path)
    parser.add_argument('--download',action='store_true')
    args = parser.parse_args()
    build(args.cache,args.download)
