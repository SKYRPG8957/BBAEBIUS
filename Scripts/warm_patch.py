"""Register both cast members before advancing either human or test input."""
from pathlib import Path
import shutil,sys
src,peer,dst=[Path(x)/'Source/BBAEBIUS' for x in sys.argv[1:4]]
if dst.resolve() in (src.resolve(),peer.resolve()):raise ValueError('Separate snapshots required')
shutil.copytree(src,dst,dirs_exist_ok=True)
path=dst/'ArenaMode.cpp'
s=path.read_text(encoding='utf8')
ref=(peer/'ArenaMode.cpp').read_text(encoding='utf8')
def replace(old,new):
    global s
    assert s.count(old)==1,old
    s=s.replace(old,new)
warm=ref[ref.index('    double WarmStart='):ref.index('    Sand::ArenaSurface Ground;')]
if 'uint32 Pending()' not in (dst/'Audience.inl').read_text(encoding='utf8'):
    warm=warm.replace('Remaining=Gallery.Pending();','Remaining=0;')
warm=warm.replace('        if(Steed.Horse->IsPSOPrecaching())++Remaining;', '''        const bool CastMissing=!Hero.Skin->GetSceneProxy()||!Rival.Skin->GetSceneProxy();
        if(Steed.Horse&&Steed.Horse->IsPSOPrecaching())++Remaining;''')
warm=warm.replace('if(QuietFrames<4 && Elapsed<45.)return true;', '''if(CastMissing||(QuietFrames<4 && Elapsed<45.))return true;''')
replace('    FPerformer Hero, Rival;', '    FPerformer Hero, Rival;\n'+warm)
replace('    Runtime->Output=UGameplayStatics::SpawnSound2D(this,CrowdSound);','''    Runtime->Output=UGameplayStatics::SpawnSound2D(this,CrowdSound);
    Runtime->Hero.Init(World,-1);
    Runtime->Rival.Init(World,Runtime->Duel.style());
    Runtime->Steed.Spawn(World);
    Runtime->Steed.Horse->SetVisibility(false);
    Runtime->WarmStart=FPlatformTime::Seconds();''')
replace('    Runtime->Play(PlayerOwner,DeltaSeconds);','''    if(Runtime->Preparing())return;
    Runtime->Play(PlayerOwner,DeltaSeconds);''')
panel=ref[ref.index('    if(R.Loading){'):ref.index('    auto Panel=')]
replace('    auto Panel=',panel+'    auto Panel=')
replace('    if(!Canvas || !Runtime||Runtime->PortraitStudy)return;',
        '    if(!Canvas || !Runtime||(Runtime->PortraitStudy&&!Runtime->Loading))return;')
replace('    if(R.Tour||R.Kinetics||R.BladeStudy)return;',
        '    if(!R.Loading&&(R.Tour||R.Kinetics||R.BladeStudy))return;')
replace('    if(Runtime->FootStudy&&Hero.Skin&&Runtime->CheckFrame>=35){','''    if(Runtime->FootStudy&&Hero.Skin&&Runtime->CheckFrame>=35){
        if(!Hero.Skin->GetSceneProxy()||Hero.Skin->IsPSOPrecaching()){
            UE_LOG(LogTemp,Error,TEXT("CAST_NOT_READY frame=%d"),Runtime->CheckFrame);
        }''')
path.write_text(s,encoding='utf8',newline='\n')
