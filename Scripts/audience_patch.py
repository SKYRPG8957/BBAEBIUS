"""Prepare a private replay of the partner crowd bake with fractional sample times."""
from pathlib import Path
from difflib import unified_diff
import sys

root=Path(__file__).resolve().parents[1]
peer=Path(sys.argv[1]).resolve()
original=(peer/"Scripts/CrowdBake.py").read_text(encoding="utf8")
before="    frame=int(start+min(105,len(track)-1-start)*cursor)"
after="""    # A cycle contains twelve forward samples. Preserve the local CMU pose
    # while avoiding jumps of eight or more source arm poses per display sample.
    span=18 if mode==2 and person%2 else 44 if mode==0 else 105
    at=start+min(span,len(track)-1-start)*cursor
    frame=int(at)
    base=Rotation.from_matrix(track[frame])
    step=base.inv()*Rotation.from_matrix(track[min(frame+1,len(track)-1)])
    sampled=base*Rotation.from_rotvec(step.as_rotvec()*(at-frame))"""
matrix="Rotation.from_matrix(track[frame]).as_rotvec()*amt"
if original.count(before)!=1 or original.count(matrix)!=1:
    raise ValueError("Inspect the field team's updated sampler")
adjusted=original.replace(before,after).replace(matrix,"sampled.as_rotvec()*amt")
saved=root/"Saved"
saved.mkdir(exist_ok=True)
(saved/"Field-Audience.patch").write_text("".join(unified_diff(
    original.splitlines(True),adjusted.splitlines(True),"a/Scripts/CrowdBake.py",
    "b/Scripts/CrowdBake.py")),encoding="utf8",newline="\n")
# Bake only in a separate directory. Consumer scripts use the same local
# BMC1 bank and portraits as the production build.
if len(sys.argv)>2:
    import shutil
    dst=saved/sys.argv[2]
    if dst.parent.resolve()!=saved or dst.exists():
        raise ValueError("Pass a new local folder name inside Saved")
    (dst/"Scripts").mkdir(parents=True)
    (dst/"Content/Field").mkdir(parents=True)
    for name in ("Spectators.bin","Movement.bin"):
        shutil.copy2(peer/"Content/Field"/name,dst/"Content/Field"/name)
    for name in ("Retarget.py","CMUTakes.json"):
        shutil.copy2(peer/"Scripts"/name,dst/"Scripts"/name)
    (dst/"Scripts/CrowdBake.py").write_text(adjusted,encoding="utf8",newline="\n")
