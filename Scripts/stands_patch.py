"""Join the team's recorded crowd bank to the Steel event mixer."""
from pathlib import Path
import shutil,sys
src,peer,dst=[Path(x)/'Source/BBAEBIUS' for x in sys.argv[1:]]
if dst.resolve() in (src.resolve(),peer.resolve()):raise ValueError('Separate snapshots required')
shutil.copytree(src,dst,dirs_exist_ok=True)
shutil.copy2(peer/'StandSound.h',dst/'StandSound.h')
def change(name,old,new):
    p=dst/name
    text=p.read_text(encoding='utf8')
    assert text.count(old)==1,(name,old)
    p.write_text(text.replace(old,new),encoding='utf8',newline='\n')
change('Duel.h','int rightStep=0,steps=0','unsigned hoofBeats=0;\n    int rightStep=0,steps=0')
change('Duel.h','sounds=steps=swishes=','hoofBeats=0;sounds=steps=swishes=')
change('StandSound.h','g.loose.speed','0.f')
change('StandSound.h','!g.cues.hooves','!g.hoofBeats')
change('StandSound.h','g.cues.hooves&','g.hoofBeats&')
change('CloseFoley.h','#include "ArenaAudio.h"','#include "ArenaAudio.h"\n#include "StandSound.h"')
change('CloseFoley.h','    ArenaAudio bed;', '''    ArenaAudio bed;
    StandSound stands;
    void world(const Game& g,float boo,float cheer,bool title,bool paused){
        stands.observe(g,boo,cheer,title,paused);
        if(!stands.loaded)
            bed.atmosphere(boo,cheer,g.climate.rain,g.climate.thunder,g.a.mounted?g.a.speed:0);
    }''')
change('CloseFoley.h','            bed.render(ambient,(n+1)/2,roar,title,phase,paused,mute);',
    '            if(!stands.loaded)bed.render(ambient,(n+1)/2,roar,title,phase,paused,mute);')
change('CloseFoley.h','float mono=ambient[','float mono=stands.loaded?0.f:ambient[')
change('CloseFoley.h','                previous=mono;', '''                previous=mono;
                if(stands.loaded){
                    stands.mix(l,r,paused);
                    const float outside=1.f-.73f*bed.shelter;
                    l*=outside;r*=outside;
                }''')
h='ArenaMode.cpp'
change(h,'    TArray<uint8> FoleyBytes;', '''    TArray<uint8> FoleyBytes,StandBytes;
    bool Lifted[4]={};
    float LastTouch[4]={};
    void HoofContacts(float Dt){
        static const FName Feet[]={TEXT("Front_Hoof_L"),TEXT("Front_Hoof_R"),TEXT("Hind_Hoof_L"),TEXT("Hind_Hoof_R")};
        Duel.hoofBeats=0;
        auto* Body=Steed.Horse;
        for(int I=0;I<4;I++){
            LastTouch[I]=FMath::Max(0.f,LastTouch[I]-Dt);
            if(!Body||!Duel.a.mounted||Duel.a.speed<.25f||!Duel.a.hp||Duel.phase!=Sand::Fight){
                Lifted[I]=false;
                continue;
            }
            int32 Joint=Body->GetBoneIndex(Feet[I]);
            if(Joint==INDEX_NONE)continue;
            double Base=Body->GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(Joint).GetOrigin().Z;
            double H=Body->GetSocketLocation(Feet[I]).Z-Body->GetComponentLocation().Z-Base;
            if(H>5.)Lifted[I]=true;
            if(H<2.8&&Lifted[I]){
                Lifted[I]=false;
                if(LastTouch[I]<=0){
                    Duel.hoofBeats|=1u<<I;
                    LastTouch[I]=.145f;
                }
            }
        }
    }''')
change(h,'    Runtime->Footfalls[0].Update','    Runtime->HoofContacts(Dt);\n    Runtime->Footfalls[0].Update')
for m,pause in [('Mixer','Paused'),('Recorded','false')]:
    change(h,m+'.bed.atmosphere(Spectators.boo,Spectators.cheer,Duel.climate.rain,Duel.climate.thunder,Duel.a.mounted?Duel.a.speed:0);',
        m+'.world(Duel,Spectators.boo,Spectators.cheer,Title,'+pause+');')
change(h,'Trace.bed.atmosphere(Runtime->Spectators.boo,Runtime->Spectators.cheer,Game.climate.rain,Game.climate.thunder,Game.a.mounted?Game.a.speed:0);',
    'Trace.world(Game,Runtime->Spectators.boo,Runtime->Spectators.cheer,Runtime->Title,false);')
change(h,'    const bool Ready=Runtime->Mixer.load(','''    FFileHelper::LoadFileToArray(Runtime->StandBytes,*(FPaths::ProjectDir()/TEXT("Stands.fol")));
    const bool StandReady=Runtime->Mixer.stands.load(Runtime->StandBytes.GetData(),Runtime->StandBytes.Num());
    UE_LOG(LogTemp,Display,TEXT("FORUM_SOUND ready=%d takes=11 bytes=%d"),int(StandReady),Runtime->StandBytes.Num());
    const bool Ready=Runtime->Mixer.load(''')
change(h,'    Runtime->Recorded.load(','    Runtime->Recorded.stands.load(Runtime->StandBytes.GetData(),Runtime->StandBytes.Num());\n    Runtime->Recorded.load(')
