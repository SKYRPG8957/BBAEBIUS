"""Bind the walkable west gate to the arena snapshot for native UE validation."""
from pathlib import Path
import sys
import shutil

root=Path(__file__).resolve().parents[1]
d=Path(sys.argv[1]).resolve()/'Source/BBAEBIUS'
if root/'Saved' not in d.parents:
    raise ValueError("Staged snapshot required")
code=Path(sys.argv[2]).resolve()/"Source/Studio/Prologue" if len(sys.argv)>2 else Path(__file__).parent/"Prologue"
for f in ("Entry.h","WestGate.inl"):
    shutil.copyfile(code/f,d/f)


def modify(name,*pairs):
    file=d/name
    src=file.read_text(encoding='utf-8-sig')
    for a,b in pairs:
        if src.count(a)!=1:raise ValueError((a,src.count(a)))
        src=src.replace(a,b)
    file.write_text(src,encoding="utf8",newline="\n")

modify("Duel.h",
    ('#include "ReadOpponent.h"','#include "ReadOpponent.h"\n#include "Entry.h"'),
    ('    RivalPlan plan;', '''    RivalPlan plan;
    ArenaStory::Entry entry;
    bool requestEntry=false;'''),
    ('        a=Fighter{}; b=Fighter{};', '''        entry.reset(requestEntry&&playerView&&field&&level==1&&!endless);
        a=Fighter{}; b=Fighter{};'''),
    ('            parked=a.p;horseYaw=yaw;', '''            if(entry.enabled){
                a.p={ArenaStory::Entry::Start,0,0};
                b.p=a.p+a.face*approach(0);
            }
            parked=a.p;horseYaw=yaw;'''),
    ('        f.p=f.p+v*dt;', '''        const V Was=f.p;
        f.p=f.p+v*dt;
        if(entry.enabled){
            entry.collide(Was.x,Was.y,f.p.x,f.p.y);
            if(dt>0)f.speed=(f.p-Was).len()/dt;
        }'''),
    ('        roundTime+=dt;elapsed+=dt;perfect=', '''        if(entry.enabled)entry.tick(a.p.x,dt);
        if(!entry.holding()){roundTime+=dt;elapsed+=dt;}
        perfect='''),
    ('                walk(b,drift*','''                if(entry.holding())drift={};
                walk(b,drift*'''))
modify("FieldCamera.inl",
    ('            Eye=Anchor+Arm*Ratio;', '''            Ratio=FMath::Min(Ratio,G.entry.cameraFraction(
                float(Anchor.X*.01),float(Anchor.Y*.01),float(Anchor.Z*.01),
                float(Arm.X*.01),float(Arm.Y*.01),float(Arm.Z*.01)));
            Eye=Anchor+Arm*Ratio;'''))
modify("ArenaAudio.h",
    ('    float cheer=0,volume=0;', '''    float cheer=0,volume=0,shelter=0;
    int notches=0,stopCount=0;
    void portcullis(const ArenaStory::Entry& story,bool title){
        if(!story.enabled||title){shelter=0;notches=stopCount=0;return;}
        shelter=1-story.outside;
        if(story.links>notches){metal=.32f+(story.links%3)*.075f;thud=.17f;impactPhase=0;}
        if(story.impacts>stopCount){metal=.59f;thud=.68f;impactPhase=0;}
        notches=story.links;stopCount=story.impacts;
    }'''),
    ('            if(pace>.1f){','''            mix*=1-.78f*shelter;
            if(pace>.1f){'''),
    ('            mix+=delay[cursor]*(.19f/32768);','            mix+=delay[cursor]*((.19f+.19f*shelter)/32768);'))
modify("ArenaMode.cpp",
    ('#include "Forum.inl"', '#include "Forum.inl"\n#include "WestGate.inl"'),
    ('    FFieldCamera Director;', '    FFieldCamera Director;\n    FWestGate Passage;'),
    ('    bool InputTest=ViewTest||','    bool GateTest=FParse::Param(FCommandLine::Get(),TEXT("ArenaGateTest"));\n    bool InputTest=GateTest||ViewTest||'),
    ('Reel=false,ViewTest=false;', 'Reel=false,ViewTest=false,GateTest=false;'),
    ('(Runtime->InputTest&&!Runtime->ViewTest)', '(Runtime->InputTest&&!Runtime->ViewTest&&!Runtime->GateTest)'),
    ('Pulse(EKeys::F,66)','Pulse(EKeys::MiddleMouseButton,66)'),
    ('    Runtime->Duel.restart();','''    Runtime->Duel.requestEntry=Runtime->Duel.playerView&&!Runtime->ViewTest;
    Runtime->Duel.restart();'''),
    ('    BuildForum(Stage);','''    BuildForum(Stage);
    if(Runtime->Duel.requestEntry)Runtime->Passage.Build(World);'''),
    ('        Mixer.trigger(Duel.sounds,Duel.impact,Transition);', '''        Mixer.portcullis(Duel.entry,Title);
        Mixer.trigger(Duel.sounds,Duel.impact,Transition);'''),
    ('    Hero.Saddle=Runtime->Steed.Update', '''    Runtime->Passage.Pose(Game.entry.enabled,Game.entry.lift,Runtime->Clock);
    Hero.Saddle=Runtime->Steed.Update'''),
    ('    Post.VignetteIntensity=Runtime->Title?', '''    Post.AutoExposureBias=.48f+(!Runtime->Title&&Game.entry.enabled?.58f*(1.f-Game.entry.outside):0.f);
    Post.VignetteIntensity=Runtime->Title?'''),
    ('        if(ViewTest){\n            Pulse(EKeys::Enter,20);','''        if(GateTest){
            Pulse(EKeys::Enter,20);Pulse(EKeys::W,66,246);
            Pulse(EKeys::V,104);Pulse(EKeys::V,162);Pulse(EKeys::V,197);
            if(CheckFrame==334){
                UE_LOG(LogTemp,Display,TEXT("ARENA_GATE_END entered=%d stop=%d"),int(Duel.entry.entered),Duel.entry.impacts);
                FPlatformMisc::RequestExit(false);
            }
            return;
        }
        if(ViewTest){
            Pulse(EKeys::Enter,20);'''),
    ('        if(Runtime->ViewTest){\n            int N=', '''        if(Runtime->GateTest){
            int N=Runtime->CheckFrame;
            if(N==52||N==98||N==120||N==145||N==170||N==201||N==227||N==279||N==326){
                UE_LOG(LogTemp,Display,TEXT("GATE frame=%d first=%d x=%.3f lift=%.3f outside=%.3f rival=%.3f elapsed=%.2f"),
                    N,int(Eyes),Game.a.p.x,Game.entry.lift,Game.entry.outside,Game.b.p.x,Game.elapsed);
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Gate%d.png"),N),false,false);
            }
        }
        if(Runtime->ViewTest){
            int N='''),
    ('            if(G.distance()>7){','''            if(G.entry.holding()&&!G.entry.moving){
                Box(519,633,402,71,C(.013f,.009f,.006f,.77f));
                Box(594,633,252,1.3f,Gold);
                Text(TEXT("서 쪽   문"),720,652,12,Gold);
                Text(TEXT("민우, 네 차례다. 문 앞으로."),720,679,17,Paper);
            }
            if(!G.entry.holding()&&G.distance()>7){'''))


modify("Afterglow.inl",
       ("        FRandomStream Stream(806);",'''        // Four oil lamps. Wind pulls the tip toward the open grille.
        // Preserve the section layout if a new round removes the passage.
        for(int I=0;I<4;++I){
            FVector Bowl(-11600.+(I/2)*615.,I%2?301.:-301.,202.);
            for(int J=0;J<10;++J){
                if(!G.entry.enabled||(Bowl-Eye).SizeSquared()>2250000.){
                    Quad(FVector::ZeroVector,FVector::ZeroVector,FVector::ZeroVector,FColor::Black);
                    continue;
                }
                const float Phase=Time*(6.7f+I*.4f)+I*4.5f;
                const float T=J/9.f;
                const float Flutter=FMath::Sin(Phase-4*T)*3.8f+FMath::Sin(2.3f*Phase+T)*1.5f;
                const float Height=21.f+FMath::Cos(Phase*1.34f)*4.f+FMath::Sin(Phase*2.1f)*1.9f;
                FVector At=Bowl+FVector(T*(Flutter+G.entry.outside*4.f),2.*T*FMath::Sin(Phase*.9f),T*Height);
                const float W=10.f-7.f*T;
                Quad(At,Across*W,Up*(W+3),FColor(255,uint8(147-72*T),21,uint8(130-100*T)));
            }
        }
        FRandomStream Stream(806);'''))


modify("FieldPilot.h",
    ("    if(style==13){",'''    if(style==14&&game.level>1){
        // Switch levels of attack on successive committed swings. The shield
        // does not cover the lower leg when held high.
        int zone=game.a.swingId%3==2&&!game.b.prone()?Head:Leg;
        keys=game.focused?0:Focus;
        if(game.a.target!=zone&&!(game.prev&Aim))keys|=Aim;
        float nearEdge=game.a.mounted?1.7f:1.4f;
        if(game.distance()>nearEdge)keys|=Sand::Forward;
        float until=game.b.swing-.38f;
        if(game.a.held){
            if(game.a.charging<.72f)keys|=Light;
        }else if(game.b.swing&&until<.206f&&until>-.03f&&!game.a.cool){
            if(game.b.target==Leg&&!game.a.mounted&&game.a.breath>=14)
                keys|=Right|Dodge;
            else keys|=Guard;
        }else if(game.a.target==zone&&game.distance()<(game.a.mounted?3.15f:2.05f)&&
            game.a.freeToAct()&&!game.a.cool&&(!game.b.swing||until<-.03f)){
            keys|=Light;
        }
        return keys;
    }
    if(style==13||style==14){'''))
