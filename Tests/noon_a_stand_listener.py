"""Prevent a world-space listener from accidentally following the first fighter."""
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1] / "Source" / "BBAEBIUS"
mode = (root / "ArenaMode.cpp").read_text(encoding="utf-8-sig")
tick = mode.split("void AArenaHUD::Tick(", 1)[1].split("void AArenaHUD::DrawHUD(", 1)[0]
assert '#include "StandSound.h"' in mode
assert tick.count("Runtime->Stands.listen(") == 1
final = tick.split("Runtime->StandView(Eye,Aim,Lens,Post);", 1)[1]
order = [final.index(name) for name in (
    "PlaceArenaCamera(PlayerOwner,ViewCamera,Eye,Angle,", "Runtime->Mixer.listen(", "Runtime->Stands.listen(",
    "Runtime->Audio(CrowdSound);")]
assert order == sorted(order)
# Eye positions use metres. A direction is a difference and never includes translation.
ear = re.sub(r"\s+", "", final[order[2]:order[3]])
for axis in "XYZ":
    assert f"float(Eye.{axis}*.01)" in ear
    assert f"float(Aim.{axis}-Eye.{axis})" in ear
assert "Duel.a" not in ear and "Duel.b" not in ear
print("Stand listener uses the final camera location and direction before mix")
