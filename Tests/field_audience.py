"""Check the private BCW2 meshes, vertex animation textures and loop seams."""
import struct
from pathlib import Path
import sys
import numpy as np

VERTEX=np.dtype([("position","<f4",3),("normal","<f4",3),
                 ("uv","<f4",4),("tint","u1",4)])


def inspect(path):
    blob=path.read_bytes()
    if struct.unpack_from("<4sHH",blob)!=(b"BCW2",18,24):
        raise ValueError("Expected 6 figures at 3 levels with 24 poses per cycle")
    offset=8
    sums=[0,0,0]
    peak=loop=0.
    worst=[(0.,) for _ in range(4)]
    for i in range(18):
        count,num,rows=struct.unpack_from("<III",blob,offset)
        offset+=12
        if not (16<=count<=16000 and num%3==0 and 3<=num<=192000 and rows==(count+1023)//1024):
            raise ValueError(f"Invalid dimensions on figure {i}")
        vertex=np.frombuffer(blob,VERTEX,count=count,offset=offset)
        offset+=count*VERTEX.itemsize
        idx=np.frombuffer(blob,"<u4",count=num,offset=offset)
        offset+=4*num
        raw=np.frombuffer(blob,"<f2",count=96*rows*1024*4,offset=offset)
        offset+=raw.nbytes
        if idx.max()>=count or not all(np.isfinite(vertex[k]).all() for k in ("position","normal","uv")):
            raise ValueError(f"Invalid mesh {i}")
        poses=raw.reshape(4,24,rows*1024,4)
        # The bake rounds world-space coordinates to half before subtracting
        # the float rest pose. At 128..256 cm the half-ULP is 0.0625 cm.
        if np.any(poses[:,:,count:]) or np.abs(poses[3,0]).max()>.0625 or not np.isfinite(poses).all():
            raise ValueError(f"Invalid offsets or padding on figure {i}")
        motion=poses[:,:,:count,:3].astype("f4")
        if np.abs(motion).max()>=205:
            raise ValueError(f"Offsets exceed the authoring limits on figure {i}")
        delta=np.linalg.norm(np.roll(motion,-1,axis=1)-motion,axis=3)
        for mode,step in enumerate(delta):
            frame,point=np.unravel_index(step.argmax(),step.shape)
            pos=vertex["position"][point]+motion[mode,frame,point]
            worst[mode]=max(worst[mode],(float(step.max()),i,frame,point,tuple(pos.round(1))))
        peak=max(peak,float(delta.max()))
        loop=max(loop,float(delta[:,-1].max()))
        sums[i//6]+=num//3
    if offset!=len(blob) or not sums[0]>sums[1]>sums[2]:
        raise ValueError("Trailing bytes or inconsistent LOD ordering")
    for label,(cm,index,frame,point,pos) in zip(("seat","cheer","boo","stand"),worst):
        print(f"{label}: {cm:.2f}cm at model={index} frame={frame} vertex={point} xyz={pos}")
    print(f"18 models, 1728 poses, triangles per tier={sums}, peak step={peak:.2f}cm, wrap={loop:.2f}cm")


if __name__=="__main__":
    inspect(Path(sys.argv[1]))
