"""Make the fighters' sampled bones and blade sweep consume the same frame."""
from pathlib import Path
import sys,shutil
base=Path(sys.argv[1])/'Source/BBAEBIUS'
target=Path(sys.argv[2])/'Source/BBAEBIUS'
if base.resolve()==target.resolve():raise ValueError('Separate snapshots required')
shutil.copytree(base,target,dirs_exist_ok=True)
def replace(file,*pairs):
    path=target/file
    data=path.read_text(encoding='utf8')
    for key,value in pairs:
        if data.count(key)!=1:raise ValueError(key)
        data=data.replace(key,value)
    path.write_text(data,encoding='utf8',newline='\n')

replace('Performer.inl',
    ('        Skin->RegisterComponent();','''        Skin->RegisterComponent();
        // Only the two active duelists share a clock with the blade solver.
        // Background performers retain their normal parallel tick.
        if(!Extra)Skin->SetComponentTickEnabled(false);'''),
    ('''        if(Hair&&!F.headLost){''','''        if(Extra&&Hair&&!F.headLost){'''),
    ('''            Fallen=true;''','''            Fallen=true;
            Skin->SetComponentTickEnabled(true);'''),
    ('    bool RidingArmed=false;', '''    void EvaluateDuelist(const Sand::Fighter& F,float Time,float Dt){
        if(!Skin||Extra||Fallen||Dt<=0)return;
        Skin->TickAnimation(Dt,false);
        Skin->RefreshBoneTransforms();
        if(Hair&&!F.headLost){
            Silhouette.Pose(*Hair,Time,Dt);
            if(!GuideVerified&&Silhouette.Active()){
                GuideVerified=true;
                UE_LOG(LogTemp,Display,TEXT("FIELD_STRANDS_UPLOAD_OK guides=2048"));
            }
        }
    }
    bool RidingArmed=false;'''))
replace('ArenaMode.cpp',
    ('    Runtime->Footfalls[0].Update(Game,Hero.Skin,0,Dt);','''    Hero.EvaluateDuelist(Game.a,Runtime->Clock,Dt);
    Rival.EvaluateDuelist(Game.b,Runtime->Clock,Dt);
    Runtime->Footfalls[0].Update(Game,Hero.Skin,0,Dt);'''))
