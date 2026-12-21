"""Integrate the A1 sound caption review with recorded arena events."""
from pathlib import Path
import shutil,sys
src,dst=[Path(x)/'Source/BBAEBIUS' for x in sys.argv[1:3]]
if src.resolve()==dst.resolve():raise ValueError('Need separate snapshots')
shutil.copytree(src,dst,dirs_exist_ok=True)
def patch(name,old,new):
    path=dst/name
    code=path.read_text(encoding='utf8')
    assert code.count(old)==1,old
    path.write_text(code.replace(old,new),encoding='utf8',newline='\n')
host='ArenaMode.cpp'
team=Path(sys.argv[3])
if (team/'Commit.txt').read_text(encoding='ascii').strip()!='00dc9c82d4a1ef66e14ddaff8554ccdc6e9deb96bfbbcef8365eaf4b0062df68':
    raise ValueError('Expected the A1 arena captions snapshot')
shutil.copy2(team/'Source/BBAEBIUS/ArenaCaptions.h',dst/'ArenaCaptions.h')
patch('ArenaCaptions.h','Hooves, Jeer,','Hooves, Jeer, Step, Wood, Ring,')
patch('ArenaCaptions.h','switch(kind) {','''switch(kind) {
            case CaptionKind::Step: return {"모래를 밟는 발소리",2,.95};
            case CaptionKind::Wood: return {"방패 나무판에 둔탁한 소리",4,1.22};
            case CaptionKind::Ring: return {"방패에 쇳소리",4,1.22};''')
patch(host,'#include "Performer.inl"','''#include "Performer.inl"
#include "ArenaCaptions.h"''')
patch(host,'    bool ShowDebug=false;', '''    bool ShowDebug=false;
    bool Subtitle=false;
    Sand::ArenaCaptions Captions;
    void Listen(float Dt){
        if(!Subtitle||Title){Captions.reset();return;}
        using Kind=Sand::CaptionKind;
        Captions.update(Duel,Dt);
        if(Duel.phase!=Sand::Fight)return;
        const auto Relative=Duel.b.p-Duel.a.p;
        if((Duel.steps&2)&&Relative.len()<8&&Sand::dot(Relative.unit(),Duel.forward())<0)
            Captions.sound(Kind::Step,2,Duel.b.p);
        if(Duel.hoofBeats)Captions.sound(Kind::Hooves,3,Duel.a.p);
        for(int I=0;I<2;I++){
            const int Bit=1<<I;
            if(!(Duel.blocks&Bit))continue;
            Captions.sound((Duel.woodBlocks&Bit)?Kind::Wood:Kind::Ring,Bit,I?Duel.b.p:Duel.a.p);
        }
    }''')
patch(host,'        if(Press(EKeys::F3))ShowDebug=!ShowDebug;', '''        if(Press(EKeys::F3))ShowDebug=!ShowDebug;
        if(Press(EKeys::F7)){Subtitle=!Subtitle;Captions.reset();}''')
patch(host,'    Runtime->Spectators.step(Game,Dt,Runtime->Title);','''    Runtime->Listen(Dt);
    Runtime->Spectators.step(Game,Dt,Runtime->Title);''')
patch(host,'            if(G.perfect>.25f)Text(','''            if(R.Subtitle&&!G.entry.holding()){
                for(int I=0;I<int(R.Captions.count());I++){
                    const auto* Cue=R.Captions.line(I);
                    const FString Label=UTF8_TO_TCHAR(Sand::ArenaCaptions::text(Cue->kind));
                    const FString Where=UTF8_TO_TCHAR(Cue->direction(G.a.p,G.forward()));
                    const float Fade=FMath::Clamp(float(Cue->remaining*7.),0.f,1.f);
                    const float Y=728.f-32.f*I;
                    Box(1016,Y-14,375,29,C(.008f,.007f,.006f,.79f*Fade));
                    Text(Where,1068,Y,12,C(.92f,.74f,.43f,Fade));
                    Text(Label,1118,Y,14,C(.98f,.95f,.87f,Fade),false);
                }
            }
            if(G.perfect>.25f)Text(''')
patch(host,'F5   그래픽     F6   날씨','F5   그래픽     F6   날씨     F7   소리 자막')
patch(host,'    bool HandStudy=FParse::Param','''    bool CaptionStudy=FParse::Param(FCommandLine::Get(),TEXT("ArenaCaptionStudy"));
    bool HandStudy=CaptionStudy||FParse::Param''')
patch(host,'                Pulse(EKeys::V,30);','''                if(CaptionStudy){
                    Pulse(EKeys::F7,44);Pulse(EKeys::M,48);Pulse(EKeys::F7,155);
                }
                Pulse(EKeys::V,30);''')
patch(host,'                const auto Wrist=Hero.Skin->GetSocketTransform(TEXT("hand_r"));','''                if(Runtime->CaptionStudy){
                    UE_LOG(LogTemp,Display,TEXT("SUBTITLE n=%d on=%d mute=%d cues=%d"),
                        N,int(Runtime->Subtitle),int(Runtime->Muted),int(Runtime->Captions.count()));
                }
                const auto Wrist=Hero.Skin->GetSocketTransform(TEXT("hand_r"));''')

# Use a separate explicitly selected timing pass. The full verification
# pass still writes every reference image and the exact stereo recording.
for expr in ('FString::Printf(TEXT("Arena%02d.png"),Id)','FString::Printf(TEXT("Action%d.png"),CheckFrame)','TEXT("Fall.png")'):
    call='FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/'+expr+',false,false);'
    patch(host,call,'if(!SampleCost)'+call)
patch(host,'    if((Runtime->RangeStudy||Runtime->GateTest||','    if(!Runtime->SampleCost&&(Runtime->RangeStudy||Runtime->GateTest||')

