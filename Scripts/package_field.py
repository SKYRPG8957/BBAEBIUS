"""Collect only the locally verified field package. Leave the test runs intact."""
import hashlib
from field_results import validate, validate_defeat, validate_pressure
from pathlib import Path
import shutil
import sys
from zipfile import ZipFile, ZIP_DEFLATED

root = Path(__file__).resolve().parents[1]
trial = Path(sys.argv[1]).resolve()
variants = {"--steel":"Steel","--stride":"Footwork","--west":"WestGate","--player":"Gladiator","--challenge":"Challenge", "--edge":"Colosseum", "--motion":"Motion", "--release":"Release", "--gallery":"Gallery"}
if len(sys.argv)>3 or (len(sys.argv)==3 and sys.argv[2] not in variants):
    raise ValueError("Pass one of --steel, --stride, --west, --player, --gallery, --release, --motion or --edge or --challenge")
name = variants[sys.argv[2]] if len(sys.argv)==3 else "Field"
target = root/"MinwooBuild"/name
steel=name=="Steel"
stride=steel or name=="Footwork"
prefix="Steel" if steel else "Stride" if stride else "West"
west = stride or name=="WestGate"
player = west or name=="Gladiator"
motion = player or name in ("Motion","Colosseum","Challenge")
challenge = name=="Challenge"
edge = player or challenge or name=="Colosseum"
if player:
    camera=Path((root/(f"Saved/{prefix}ViewCheck.txt" if west else "Saved/CombatantCamera.txt")).read_text(encoding="utf-8-sig").strip())
    sys.path.insert(0,str(root/"Tests"))
    from field_view import check as camera_check
    camera_check(camera)
    exe="Windows/BBAEBIUS/Binaries/Win64/BBAEBIUS.exe"
    def sha(path):
        with path.open("rb") as f:
            return hashlib.file_digest(f,"sha256").hexdigest()
    if sha(trial/exe)!=sha(camera/exe):
        raise ValueError("Camera and campaign builds differ")
    if west:
        from field_gate import check as gate_check
        gate=Path((root/f"Saved/{prefix}GateCheck.txt").read_text(encoding="utf-8-sig").strip())
        gate_check(gate)
        if sha(trial/exe)!=sha(gate/exe):
            raise ValueError("Gate and campaign builds differ")
    if stride:
        from field_foley import check as foley_check
        from plant_study import check as feet_check
        foley_check(gate,True,steel)
        foley_check(trial,steel=steel)
        feet,base=[Path((root/"Saved"/f"{x}.txt").read_text(encoding="utf-8-sig").strip()) for x in (("SteelPlant","SteelPlantRef") if steel else ("Plant","PlantRef"))]
        feet_check(feet,base)
        if sha(feet/exe)!=sha(trial/exe):
            raise ValueError("Footwork and campaign builds differ")
        if steel:
            from guard_study import check as guard_check
            guard=Path((root/"Saved/SteelGuard.txt").read_text(encoding="utf-8-sig").strip())
            guard_check(guard)
            for folder in (feet,base,camera,gate,guard):
                for f in (exe,"Windows/BBAEBIUS/Close.fol","Windows/BBAEBIUS/Content/Paks/BBAEBIUS-Windows.pak"):
                    if sha(folder/f)!=sha(trial/f):raise ValueError((folder,f))
checks = {
    "ArenaVerify": "ARENA_VERIFY_END",
    "ArenaInputTest": "ARENA_INPUT_END title=0 paused=0",
    "ArenaInjury": "ARENA_INJURY_END hero=0 other=0",
    "ArenaTour": "ARENA_TOUR_END prone=1 crawl=1",
}
if motion:
    checks["ArenaKinetics"]="KINETICS_END frames=1485"
for name, marker in checks.items():
    log = (trial/(name+".log")).read_text(encoding="utf-8", errors="replace")
    if marker not in log or any(s in log for s in ("Fatal error:", ": Error:", "Ensure condition failed:")):
        raise ValueError(name)
    if stride and "CLOSE_FOLEY ready=1 takes=34 rate=48000 channels=2 bytes=1331202" not in log:
        raise ValueError(name+" sound bank unavailable")
    if player and ("AUDIENCE posed_profiles=18 clips=4 samples=24" not in log or "LogExit: Exiting." not in log):
        raise ValueError(name+" crowd or clean exit missing")
    if steel and ("PORTRAIT_AIR linked=1" not in log or "CAST_GAZE outfit=-1 ready=1" not in log):
        raise ValueError(name+" materials unavailable")
    if name == "ArenaVerify":
        if player:
            stage,wins=validate_pressure(log)
        elif challenge:
            validate_defeat(log)
        else:
            validate(log)
        if edge:
            sys.path.insert(0,str(root/"Tests"))
            from field_touches import check
            check(log)
            if "BLADE_TOUCH fighter=0" not in log or "BLADE_TOUCH fighter=1" not in log:
                raise ValueError("Both fighters must make contact")
    if motion and "MOTION BANK clips=21 frames=4574 bytes=686192" not in log:
        raise ValueError(f"Motion bank not loaded in {name}")
source = trial/"Windows"
for path in ["BBAEBIUS.exe", "BBAEBIUS/Binaries/Win64/BBAEBIUS.exe", "BBAEBIUS/Content/Paks/BBAEBIUS-Windows.ucas"]:
    if not (source/path).stat().st_size:
        raise ValueError(path)
target.mkdir(exist_ok=False)
windows = target/"Windows"
shutil.copytree(source, windows, ignore=shutil.ignore_patterns("Saved", "*.pdb", "*.log"))
shutil.copy2(root/"Docs"/"전장 안내.txt", windows)
if stride:
    shutil.copy2(root/"Docs"/"FOLEY.md",windows)
    with (windows/"전장 안내.txt").open("a",encoding="utf8") as note:
        note.write("공격과 회피에는 호흡이 소모됩니다. 숨이 차면 검이 느려지고 피해량이 줄어듭니다. 공격 사이에 거리를 벌려 회복하세요. 준비 중 F로 방어로 바꿀 수 있습니다.\n")
reference = trial.parent/"BBAEBIUS"/"Docs"
shutil.copy2(reference/"IMPACT.md", windows)
if motion or "--gallery" in sys.argv or "--release" in sys.argv:
    shutil.copy2(reference/"FIELD.md", windows)
if motion:
    shutil.copy2(root/"Docs"/"MOTION.md", windows)
    guide=windows/"전장 안내.txt"
    with guide.open("a",encoding="utf8") as note:
        note.write("\n추가 모션은 CMU Graphics Lab의 자료를 사용했습니다. 출처와 변환 방식은 MOTION.md에 있습니다.\n")
if edge:
    shutil.copy2(root/"Docs"/"CONTACT.md", windows)
    if (trial.parent/"BBAEBIUS/Source/BBAEBIUS/Portico.inl").is_file():
        shutil.copy2(root/"Docs"/"SURFACES.md", windows)
    with guide.open("a",encoding="utf8") as note:
        if (trial.parent/"BBAEBIUS/Source/BBAEBIUS/Arms.h").is_file() and "LanceTip" in (
                trial.parent/"BBAEBIUS/Source/BBAEBIUS/Arms.h").read_text(encoding="utf8"):
            note.write("기마 창 적용판입니다. 말에서 내리면 검을 듭니다. 창날이 적을 지나쳤을 때는 뒤로 물러나 거리를 조절하세요.\n")
        if west:
            note.write("첫 경기는 서문 통로에서 시작합니다. W로 다가가 철문이 올라가면 모래 위로 걸어 나가세요. 문을 통과하기 전까지 상대는 기다립니다.\n")
        if player:
            note.write(f"개발판입니다. 직진과 머리 베기를 반복한 시험은 {wins}승 후 {stage}전에서 패하고 다시 시작했습니다. 이 판의 우승과 무한 도전은 별도 검증이 필요합니다.\n")
        if challenge:
            note.write("이 빌드의 자동 플레이는 4승 후 최종전에서 패하고 1라운드로 복귀했습니다. 우승 이후 진행은 이 빌드에서 미확인입니다.\n")
        note.write("검의 궤적과 방패가 맞닿는 위치로 부위를 판정합니다. 기마 근접전에서는 휠을 클릭해 상대의 위치를 확인하세요. 자세한 규칙은 CONTACT.md에 있습니다.\n")
archive = target/"BBAEBIUS-Field-Win64.zip"
with ZipFile(archive,"x",compression=ZIP_DEFLATED,compresslevel=1) as z:
    for item in sorted(windows.rglob("*")):
        if item.is_file():
            z.write(item,item.relative_to(windows))
with ZipFile(archive) as z:
    error=z.testzip()
    if error:
        raise OSError(error)
    print(len(z.infolist()), "files verified")
with archive.open("rb") as f:
    digest=hashlib.file_digest(f, "sha256").hexdigest()
archive.with_suffix(".sha256").write_text(f"{digest}  {archive.name}\n",encoding="ascii")
print(archive, digest)
