"""Apply close-combat presentation and input changes to a clean west-gate snapshot."""
from pathlib import Path
import sys
import shutil

src=Path(sys.argv[1])/'Source/BBAEBIUS'
dst=Path(sys.argv[2])/'Source/BBAEBIUS'
here=Path(__file__).parent
if src.resolve()==dst.resolve():
    raise ValueError("The reference build must be preserved")
shutil.copytree(src,dst,dirs_exist_ok=True)

def replace(name,*changes):
    path=dst/name
    data=path.read_text(encoding='utf-8-sig')
    for a,b in changes:
        if data.count(a)!=1:
            raise ValueError((name,a,data.count(a)))
        data=data.replace(a,b)
    path.write_text(data,encoding='utf8',newline='\n')

replace("Duel.h",
    ('int exposed=-1,pendingAttack=0;', '''int exposed=-1,pendingAttack=0;
    float evadeBuffer=0;
    V evadeWish;
    static V pivot(V current,V target,float limit){
        if(target.len()<.001f||limit<=0)return current;
        float x=dot(current,target),y=dot(current.right(),target);
        float arc=atan2f(y,x);
        if(fabsf(arc)<=limit)return target.unit();
        float step=cap(arc,-limit,limit);
        return (current*cosf(step)+current.right()*sinf(step)).unit();
    }'''),
    ('bufferTime=0;exposed=-1;pendingAttack=0;', 'bufferTime=evadeBuffer=0;exposed=-1;pendingAttack=0;'),
    ('b.face=line.unit()*(-1);','''if(!field)b.face=line.unit()*(-1);
            else{
                // A planted foot cannot follow a sidestep all the way through a cut.
                float turn=3.60f+.87f*plan.tempo;
                if(b.swing>0)turn*=.44f*cap((b.swing-.50f)/.24f);
                if(b.dodge||b.knock||b.stun||b.broken||!b.hp)turn=0;
                if(b.prone())turn*=.43f;
                b.face=pivot(b.face,line*(-1),dt*turn*(1-.34f*b.trauma.limp));
            }'''),
    ('else if(wish.len()>0)a.face=wish;', '''else if(wish.len()>0)a.face=playerView&&!a.mounted?pivot(a.face,wish,dt*11.5f):wish;'''),
    ('if((tap&Guard) && a.freeToAct()', '''if(playerView&&(keys&Guard)&&a.held&&a.freeToAct()){
                a.held=0;a.charging=0;
            }
            if((tap&Guard) && a.freeToAct()'''),
    ('a.block=(keys&Guard)&&a.freeToAct()', '''evadeBuffer=fmaxf(0,evadeBuffer-dt);
            if(playerView&&(tap&Dodge)&&(!a.swing||a.swing<=.115f)&&a.dodge<=.085f){
                evadeWish=wish.len()?wish:view*(-1);
                evadeBuffer=.126f;
            }
            if(a.stun||a.knock||a.broken||a.ankle||a.root||a.legLost||a.mounted||
               a.breath<14||(tap&(Light|Heavy|Shove))||((tap&Guard)&&!(tap&Dodge)))evadeBuffer=0;
            a.block=(keys&Guard)&&a.freeToAct()'''),
    ('if((tap&Dodge)&& !a.mounted', 'if(((tap&Dodge)||evadeBuffer>0)&& !a.mounted'),
    ('a.dashDir=wish.len()?wish:view*(-1);','a.dashDir=evadeBuffer?evadeWish:wish.len()?wish:view*(-1);evadeBuffer=0;'),
    ('else v=f.face*(f.swing>.38f && f.swing<.53f?2.7f:0);','''else if(field && &f==&b){
                // Smooth push-off and plant, same travel as the old square impulse.
                float push=cap((.63f-f.swing)/.25f);
                v=f.face*(3.24f*sq(sinf(.5f*Tau*push)));
            }else v=f.face*(f.swing>.38f && f.swing<.53f?2.7f:0);'''),
    ('if(entry.holding())drift={};','''if(entry.holding()||b.swing||b.knock||b.dodge||b.stun)drift={};'''),
    ('float Accel=(wish.len()<.1f||a.swing||dist<3.8f)?32:16;', '''float Accel=(wish.len()<.1f||a.swing||dist<3.8f)?32:16;
                if(playerView&&!a.mounted){
                    if(wish.len()<.1f)Accel=46;
                    else if(dot(travel,wish)<0)Accel=53;
                    else if(travel.len()<1.9f)Accel=39;
                }'''))
replace('RivalPlan.inl',
    ('if(distance>6.f){','''if(dot(b.face,(a.p-b.p).unit())<.68f){
            b.block=false;g.think=fmaxf(.055f,g.think);return;
        }
        if(distance>6.f){'''),
    ('if(counter&&rank>=2)b.target=previous==Head&&!a.legLost?Leg:Chest;', '''if(counter&&rank>=2){
            // Vary the answer to a repeated high cut. Never read a pending input.
            float choice=g.rng.roll();
            if(previous==Head&&!a.legLost&&choice<.48f)b.target=Leg;
            else if(choice<.75f)b.target=Chest;
            else b.target=previous==Arm?Head:Arm;
        }'''))
replace('Armory.inl',('        FVector Goal=Point-Sword->GetComponentLocation();','''        // Constrain lateral tracking about the body, not the offset hand.
        // Preserve the reach toward a shield directly in front of the fighter.
        if(Opponent&&!F.mounted&&!F.prone()){
            const FVector Base=WorldPoint(F.p);
            const FVector Relative=Point-Base;
            const double Depth=FMath::Max(55.,Relative|Front);
            const double Spread=(F.move==Sand::Thrust?.16:.24)*Depth;
            Point=Base+Front*Depth+Side*FMath::Clamp(Relative|Side,-Spread,Spread)+Up*(Relative|Up);
        }
        FVector Goal=Point-Sword->GetComponentLocation();'''))


replace('Duel.h',
    ('int level=1,phase=Fight,prev=0,sounds=0,','int steps=0,swishes=0,contacts=0,blocks=0,deflections=0;\n    int level=1,phase=Fight,prev=0,sounds=0,'),
    ('sounds|=Whoosh;', 'sounds|=Whoosh;swishes|=(&f==&a?1:2);'),
    ('sounds|=d>0?Hit:Clash;', '''sounds|=d>0?Hit:Clash;
            int ear=&t==&a?1:2;
            contacts|=ear;
            if(d==0){blocks|=ear;if(timed)deflections|=ear;}'''),
    ('sounds|=StepDust;', 'sounds|=StepDust;steps|=(&f==&a?1:2);'),
    ('sounds=0;dt=cap(dt,0,.1f);','sounds=steps=swishes=contacts=blocks=deflections=0;dt=cap(dt,0,.1f);'))
shutil.copyfile(here/'CloseFoley.h',dst/'CloseFoley.h')
replace("ArenaMode.cpp",
    ('#include "ArenaAudio.h"','#include "CloseFoley.h"'),
    ('Sand::ArenaAudio Mixer;', 'TArray<uint8> FoleyBytes;\n    Sand::CloseFoley Mixer;'),
    ('Sand::ArenaAudio Recorded;','Sand::CloseFoley Recorded;'),
    ('Recorded.atmosphere(', 'Recorded.bed.atmosphere('),
    ('Recorded.trigger(Duel.sounds,Duel.impact,Transition);','Recorded.trigger(Duel,Title,false,Transition);'),
    ('int16 Samples[800];','int16 Samples[3200];'),
    ('Recorded.render(Samples,800,','Recorded.render(Samples,1600,'),
    ('Mixer.atmosphere(', 'Mixer.bed.atmosphere('),
    ('''        Mixer.portcullis(Duel.entry,Title);
        Mixer.trigger(Duel.sounds,Duel.impact,Transition);''','''        Mixer.trigger(Duel,Title,Paused,Transition);'''),
    ('Wave->GetAvailableAudioByteCount()<3072','Wave->GetAvailableAudioByteCount()<8192'),
    ('int16 Samples[512];','int16 Samples[1024];'),
    ('CrowdSound->NumChannels=1;', 'CrowdSound->NumChannels=2;'),
    ('Sand::ArenaAudio::Rate','Sand::CloseFoley::Rate'),
    ('Runtime=new FArenaRuntime;', '''Runtime=new FArenaRuntime;
    FFileHelper::LoadFileToArray(Runtime->FoleyBytes,*(FPaths::ProjectDir()/TEXT("Close.fol")));
    const bool Ready=Runtime->Mixer.load(Runtime->FoleyBytes.GetData(),Runtime->FoleyBytes.Num());
#if !UE_BUILD_SHIPPING
    Runtime->Recorded.load(Runtime->FoleyBytes.GetData(),Runtime->FoleyBytes.Num());
#endif
    UE_LOG(LogTemp,Display,TEXT("CLOSE_FOLEY ready=%d takes=%d rate=%d channels=2 bytes=%d"),
        int(Ready),Sand::CloseFoley::Count,Sand::CloseFoley::Rate,Runtime->FoleyBytes.Num());'''))
replace('FieldDress.inl',
    ('0x9e1625','0x7a2b27'),('0xde9d50','0xbe9357'))
replace('Mantle.h',
    ('expf(-dt*4.1f)','expf(-dt*6.8f)'),
    ('Tint color=i==0||i==Width-1||j==Length-2?stitch:fabric;', '''bool selvage=i==0||i==Width-1||j==Length-2;
            Tint color=selvage?stitch:fabric;'''),
    ('cloth.put(node.p,node.normal,color);','''float u=float(x)/Width,v=float(y)/Length;
                float fold=.82f+.133f*cosf(26*u+v*1.7f)+.058f*sinf(48*u-v*2.4f);
                float hem=1-.32f*cap((v-.78f)*5.f)*(.65f+.35f*sinf(21*u));
                float dye=.95f+.05f*sinf(31*u+v*19)*cosf(42*v-13*u);
                float shadow=.68f+.32f*cap(5*v);
                float fade=fold*hem*dye*shadow;
                cloth.put(node.p,node.normal,shade(color,fade));'''))


replace('ArenaMode.cpp',('    if(Runtime->Reel)Runtime->Capture();','''    if(Runtime->Reel)Runtime->Capture();
    if((Runtime->GateTest||(Runtime->Verify&&!Runtime->Kinetics&&!Runtime->Tour&&!Runtime->BladeStudy&&!Runtime->Injury))&&
       Runtime->CheckFrame>0&&Runtime->CheckFrame<=1200){
        auto& Trace=Runtime->Recorded;
        Trace.bed.atmosphere(Runtime->Spectators.boo,Runtime->Spectators.cheer,Game.climate.rain,Game.climate.thunder,Game.a.mounted?Game.a.speed:0);
        Trace.trigger(Game,Runtime->Title,false,Runtime->Transition);
        int16 Block[1600];
        Trace.render(Block,800,Game.cheer,Runtime->Title,Game.phase,false,false);
        Runtime->Soundtrack.Append(reinterpret_cast<uint8*>(Block),sizeof(Block));
        if(Game.steps||Game.contacts||Game.swishes)
            UE_LOG(LogTemp,Display,TEXT("FOL frame=%d steps=%d cut=%d contact=%d block=%d issued=%u"),
                Runtime->CheckFrame,Game.steps,Game.swishes,Game.contacts,Game.blocks,Trace.issued);
        if(Runtime->CheckFrame%180==0||Runtime->CheckFrame==334||Runtime->CheckFrame==1200)
            FFileHelper::SaveArrayToFile(Runtime->Soundtrack,*(FPaths::ProjectSavedDir()/TEXT("Close.pcm")));
    }'''))
