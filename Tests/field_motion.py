"""Inspect the separate field workspace's retarget output without writing to it."""
import argparse
import importlib.util
from pathlib import Path
import sys

import numpy as np
from scipy.spatial.transform import Rotation


def report(source, cache, names):
    sys.dont_write_bytecode = True
    spec = importlib.util.spec_from_file_location("field_retarget", source/"Scripts/Retarget.py")
    tool = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(tool)
    total = 0
    worst = 0.
    for name in names:
        pos, rot = tool.take(cache, name, online=False)
        # Omit calibration and the initial transition. These are whole take
        # diagnostics, independent of the specific game playback windows.
        root, q, posed = tool.frames(pos, rot, 60, len(pos['Hips'])-1, tool.heading(pos), step=2)
        assert len(root)>2 and q.shape==(len(root),18,4)
        assert np.isfinite(q).all() and np.isfinite(posed).all()
        assert np.max(np.abs(np.linalg.norm(q, axis=2)-1.)) < 1.e-5
        cosine = np.sum(q[1:]*q[:-1], axis=2)
        flips = int((cosine < -1.e-6).sum())
        if flips:
            frame,joint = np.unravel_index(cosine.argmin(),cosine.shape)
            print(f"{name} hemisphere_flips={flips} min_dot_frame={60+frame*2} bone={tool.BONES[joint+1]} dot={cosine.min():.5f}")
        # Independently compose rotations and translation from the exported
        # local joints, simulating float32 animation data consumed by the game.
        local = Rotation.from_quat(q.astype('f').reshape(-1,4)).as_matrix().reshape(len(root),18,3,3)
        world = np.empty((len(root),19,3,3))
        world[:,0] = np.eye(3)
        body = np.empty_like(posed)
        body[:,0] = body[:,1] = root.astype('f')
        for i in range(1,19):
            parent = tool.PARENT[i]
            world[:,i] = world[:,parent] @ local[:,i-1]
            if i>1:
                body[:,i] = body[:,parent]+world[:,parent] @ (tool.REF[i]-tool.REF[parent])
        error = np.linalg.norm(body-posed, axis=2).max()
        assert error < .001, (name, error)
        feet = np.array([[-5.,0,-10.9],[17.,0,-10.9],[10.,0,-1],[0.,0,0]])
        soles = body[:,[11,18],None,:]+feet @ world[:,[11,18]].swapaxes(-1,-2)
        clearance = np.min(soles[:,:,:,2],axis=(1,2))-1.
        worst = max(worst,-clearance.min())
        print(f"{name} frames={len(q)} fk_cm={error:.6f} sole_min_cm={clearance.min():.2f}"
              f" below_1cm={(clearance<-1.).sum()} max_deg={np.degrees(2*np.arccos(np.abs(cosine).min())):.1f}")
        total += len(q)
    if not total:
        raise ValueError("No local motion takes found")
    print(f"takes={len(names)} samples={total} worst_sole_depth_cm={worst:.2f}")


if __name__=="__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument('source',type=Path)
    parser.add_argument('cache',type=Path)
    parser.add_argument('takes',nargs='*')
    args=parser.parse_args()
    report(args.source, args.cache, args.takes or sorted(p.stem for p in args.cache.glob('*.bvh')))
