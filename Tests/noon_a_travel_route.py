from pathlib import Path
src = Path(__file__).resolve().parents[1] / "Source/BBAEBIUS"
drive = (src / "EdgeRig.inl").read_text(encoding="utf-8").split("bool Strike(")[1].split("void Check(")[0]
for assignment in ("Action.slide=Owner.sliding();", "Action.air=Owner.posture.airborne();"):
    assert drive.count(assignment) == 1
    assert drive.index(assignment) < drive.rindex("Live.sample(")
    assert drive.index(assignment) > drive.index("Collect(Sample.frame.rig")
trace = (src / "StrikePath.h").read_text(encoding="utf-8")
assert "a.slide&&c.zone==Leg" in trace and "out.airborne=a.air;" in trace
assert "Hit.zone=" not in drive
print("real posture supplied, slide classification requires a measured leg")
