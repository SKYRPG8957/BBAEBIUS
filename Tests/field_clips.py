"""Read a local BMC1 animation file, without loading its producer or a game."""
from pathlib import Path
from struct import unpack_from
import sys

import numpy as np


def inspect(blob):
    magic, count, bones = unpack_from("<4sHH",blob)
    if (magic,count,bones)!=(b'BMC1',21,18):
        raise ValueError('Incompatible clip table')
    pos=8
    total=flips=0
    for clip in range(count):
        size,rate=unpack_from("<HH",blob,pos)
        pos+=4
        if size<2 or rate!=(60 if clip<16 else 30):
            raise ValueError(f"clip {clip} frame count or sample rate")
        stride=3+4*bones
        frames=np.frombuffer(blob,dtype="<i2",offset=pos,count=size*stride).reshape(size,stride)
        pos+=size*stride*2
        root=frames[:,:3]*.01
        q=frames[:,3:].reshape(-1,bones,4)/32767.
        norms=np.linalg.norm(q,axis=2)
        if np.max(np.abs(norms-1.))>.000035 or np.min(root[:,2])<12 or np.max(abs(root))>200:
            raise ValueError(f"clip {clip} corrupt pelvis or local rotation")
        q/=norms[...,None]
        if 6<=clip<=9:
            seam=(q[0]*q[-1]).sum(axis=1)
            if min(abs(seam))<.999999 or not np.array_equal(root[0],root[-1]):
                raise ValueError(f"clip {clip} open gait cycle")
        dots=(q[:-1]*q[1:]).sum(axis=2)
        opposite=(dots<0).sum()
        degrees=np.rad2deg(2*np.arccos(abs(dots).clip(0,1)))
        mid=q[:-1]+q[1:]*np.where(dots<0,-1,1)[...,None]
        mid/=np.linalg.norm(mid,axis=2,keepdims=True)
        # Guard against long-arc interpolation across the sign boundary.
        half=np.rad2deg(2*np.arccos(abs((mid*q[:-1]).sum(axis=2)).clip(0,1)))
        if not np.isfinite(mid).all() or np.max(abs(half-degrees*.5))>.00001:
            raise ValueError(f"clip {clip} bad midpoint")
        print(f"clip={clip:02d} frames={size} hz={rate} flips={opposite} max_deg={degrees.max():.2f}")
        total+=size
        flips+=opposite
    if pos!=len(blob):
        raise ValueError('Trailing animation data')
    print(f"{count} clips, {total} poses, {flips} opposite-sign pairs, 4 closed gait loops")
    return total


if __name__=="__main__":
    inspect(Path(sys.argv[1]).read_bytes())
