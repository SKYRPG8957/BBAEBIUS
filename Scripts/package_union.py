"""Package the exact cast, crowd, sound banks and controller used for offscreen UE studies."""
from pathlib import Path
import sys,hashlib,shutil,json,zipfile
from field_results import validate_pressure
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'Tests'))
import plant_study,guard_study,field_foley,field_gate,field_view,field_touches
trial=Path(sys.argv[1]).resolve()
stage=trial/'Windows'
variants={'--pace':'ArenaPace','--palm':'ArenaPalm','--reach':'ArenaReach',
          '--rim':'ArenaRim','--arena':'ArenaOptical','--iris':'ForumIris'}
revision=next((name for option,name in variants.items() if option in sys.argv),'Forum')
if revision.startswith('Arena') and '--arena' not in sys.argv:
    raise ValueError('Provide --arena and the pre-correction movement baseline')
out=root/'MinwooBuild'/revision
def sha(file):
    with file.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
binary=sha(stage/'BBAEBIUS/Binaries/Win64/BBAEBIUS.exe')
if sha(stage/'BBAEBIUS/Stands.fol')!='1d0698cfcb62794bbc1c6a2ee07661dcb78d7bb6f66fee70faae35f370044ebe':raise ValueError('Crowd bank')
def log_of(folder,name,end):
    text=(folder/f'{name}.log').read_text(encoding='utf8',errors='replace')
    for token in ('LogExit: Exiting.', 'ARENA_READY wait=', 'CLOSE_FOLEY ready=1','FORUM_SOUND ready=1',
                  'AUDIENCE posed_profiles=12 clips=6 samples=24 lods=4','CAST_GAZE outfit=-1 ready=1',
                  'PORTRAIT_AIR linked=1',end):
        if token not in text:raise ValueError((name,token))
    if any(token in text for token in (': Error:', 'Fatal error:','Ensure condition failed:')):raise ValueError(name)
    if revision!='Forum' and 'is not a valid parent' in text:raise ValueError('dynamic material parent')
    return text
if revision!='Forum':
    log_of(trial,'ArenaTour','ARENA_TOUR_END prone=1 crawl=1')
    log_of(trial,'ArenaKinetics','KINETICS_END frames=1485')
def study(name,end):
    folder=sorted(trial.glob(f'Study-{name}-*'))[-1]
    if (folder/'Build.txt').read_text(encoding='ascii').strip().lower()!=binary:raise ValueError(name+' binary')
    return folder,log_of(folder,name,end)
if revision.startswith('Arena'):
    feet,_=study('Feet','ARENA_FEET_END')
else:
    log_of(trial,'Feet','ARENA_FEET_END')
    feet=trial
plant_study.read(feet)
guard_study.check(study('Guard','ARENA_GUARD_END')[0],surfaces=revision in ('ArenaRim','ArenaReach','ArenaPalm','ArenaPace'))
if revision in ('ArenaReach','ArenaPalm','ArenaPace'):
    import hand_study,rebound
    hand_study.check(study('Hand','ARENA_HAND_END')[0],grip=revision in ('ArenaPalm','ArenaPace'))
    rebound.check(study('Guard','ARENA_GUARD_END')[0])
    rebound.check(study('Range','ARENA_GUARD_END')[0],extended=True)
if revision=='ArenaPace':
    import range_mix,profile_arena
    range_mix.check(study('Range','ARENA_GUARD_END')[0])
    profile=sorted(trial.glob('Profile-1080-*'))[-1]
    if (profile/'Build.txt').read_text(encoding='ascii').strip().lower()!=binary:raise ValueError('profile binary')
    profile_arena.check(profile)
campaign,trace=study('ArenaVerify','ARENA_VERIFY_END')
print('campaign',validate_pressure(trace))
field_touches.check(trace)
field_foley.check(campaign,steel=True,install=trial)
field_view.check(study('View','ARENA_VIEW_END')[0])
gate=study('Gate','ARENA_GATE_END')[0]
field_gate.check(gate)
field_foley.check(gate,gate=True,steel=True,install=trial)
portrait,film=study('Portrait','ARENA_PORTRAIT_END')
for frame,wet in [(64,0),(113,1),(166,0)]:
    if f'PORTRAIT_FILM frame={frame} wet={wet}.000' not in film:raise ValueError('skin')
    if (portrait/f'Test/Saved/Skin{frame}.png').stat().st_size<50000:raise ValueError('portrait missing')
study('ArenaInputTest','ARENA_INPUT_END title=0 paused=0')
study('ArenaInjury','ARENA_INJURY_END hero=0 other=0')
if revision.startswith('Arena'):
    import arm_carry
    arm_carry.check(Path(sys.argv[sys.argv.index('--arena')+1])/'ArenaKinetics.log',trial/'ArenaKinetics.log')
if '--check' in sys.argv:sys.exit(0)
out.mkdir(exist_ok=False)
target=out/'Windows'
shutil.copytree(stage,target,ignore=shutil.ignore_patterns('Saved','*.log','*.pdb'))
for item in stage.rglob('*'):
    if item.is_file() and 'Saved' not in item.relative_to(stage).parts and item.suffix not in ['.log','.pdb']:
        if sha(item)!=sha(target/item.relative_to(stage)):raise ValueError(item)
for doc in ['전장 안내.txt','FOLEY.md','MOTION.md','FORUM.md']:
    shutil.copy2(root/'Docs'/doc,target)
shutil.copy2(trial.parent/'BBAEBIUS/Docs/IMPACT.md',target)
shutil.copy2(root/'Saved/PartnerGaze7/ArenaRecordings.json',target)
with (target/'전장 안내.txt').open('a',encoding='utf8') as file:
    file.write('\n처음에는 경기장 준비가 끝날 때까지 기다려 주세요. 자세한 변경과 검수 범위는 FORUM.md에 있습니다.\n')
if revision=='ArenaPace':
    shutil.copy2(root/'Docs/PACE.md',target)
archive=out/f'BBAEBIUS-{revision}-Win64.zip'
with zipfile.ZipFile(archive,'x',compression=zipfile.ZIP_DEFLATED,compresslevel=1) as z:
    for item in sorted(target.rglob('*')):
        if item.is_file():z.write(item,item.relative_to(target))
with zipfile.ZipFile(archive) as z:
    error=z.testzip()
    if error:raise ValueError(error)
    print(len(z.infolist()),'files verified')
digest=sha(archive)
archive.with_suffix('.sha256').write_text(f'{digest}  {archive.name}\n',encoding='ascii')
print(archive,digest)
