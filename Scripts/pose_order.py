"""Use UE's normal skeletal tick once per frame, after gameplay sets the pose."""
from pathlib import Path
import shutil,sys
src=Path(sys.argv[1])/'Source/BBAEBIUS'
dst=Path(sys.argv[2])/'Source/BBAEBIUS'
if src.resolve()==dst.resolve():raise ValueError('Need separate snapshots')
shutil.copytree(src,dst,dirs_exist_ok=True)
path=dst/'ArenaMode.cpp'
data=path.read_text(encoding='utf8')
anchor='    Runtime->Footfalls[0].Update(Game,Hero.Skin,0,Dt);'
assert data.count(anchor)==1
data=data.replace(anchor,'''    // Let UE submit the final bone buffers, cloth and groom. Keep each
    // skinned component ordered after its input provider, including respawns.
    if(!Hero.Fallen)Hero.Skin->AddTickPrerequisiteActor(this);
    if(!Rival.Fallen)Rival.Skin->AddTickPrerequisiteActor(this);
'''+anchor)
path.write_text(data,encoding='utf8',newline='\n')
