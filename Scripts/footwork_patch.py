"""Superimpose a two-bone guarded side step on the 65-bone player rig."""
import shutil
from pathlib import Path
import sys

src=Path(sys.argv[1])/'Source/BBAEBIUS'
dst=Path(sys.argv[2])/'Source/BBAEBIUS'
if dst.resolve()==src.resolve():raise ValueError('Need separate snapshot')
shutil.copytree(src,dst,dirs_exist_ok=True)
def patch(name,*pairs):
    path=dst/name
    data=path.read_text(encoding='utf8')
    for a,b in pairs:
        if data.count(a)!=1:raise ValueError((name,a,data.count(a)))
        data=data.replace(a,b)
    path.write_text(data,encoding='utf8',newline='\n')

patch('Duel.h',('f.step+=dt*f.speed*3.45f;','''// One half-cycle is the distance between alternating footfalls.
        bool shuffle=field&&!f.mounted&&!f.prone()&&!f.legLost&&!f.knock&&!f.dodge&&
            (f.block||f.held||fabsf(dot(f.stride,f.face.right()))>.48f);
        f.step+=dt*f.speed*(shuffle?.5f*Tau/.44f:3.45f);'''),
    ('if(a.mounted){\n                    Pace=', '''if(playerView&&a.block&&!a.mounted)Pace=fminf(Pace,3.28f);
                if(a.mounted){
                    Pace='''))
patch('Recorded.h',('    float Extension=','''    float Shuffle=0,FootPhase=0,FootX=0,FootY=0;
    float Extension='''))
patch('Performer.inl',('    float Pain=','''    float FootMix=0,FootX=0,FootY=0;
    float Pain='''),
    ('        M.NoShield=Arm;', '''        if(!Extra&&!F.mounted&&!Leg&&!OtherLeg&&!F.knock&&!F.prone()&&!F.stun&&!F.dodge){
            // Preserve the authored weapon and shield pose, including hits.
            float Across=dot(F.face.right(),F.stride);
            float Along=dot(F.face,F.stride);
            bool Short=F.block||F.held||fabsf(Across)>.48f;
            float Moving=cap(F.speed*3.f);
            FootMix=FMath::FInterpConstantTo(FootMix,Short?Moving:0.f,Dt,9.f);
            if(Short&&Moving>0){
                float Follow=1-expf(-Dt*32.f);
                FootX+=(Along-FootX)*Follow;FootY+=(Across-FootY)*Follow;
            }
            M.Shuffle=FootMix;M.FootPhase=F.step;M.FootX=FootX;M.FootY=FootY;
        }else FootMix=FootX=FootY=0;
        M.NoShield=Arm;'''))
patch('CastMotion.cpp',
    ('static void FloorLeg(FPoseContext& Out,int N,double Weight)', 'void FloorLeg(FPoseContext& Out,int N,double Weight) const'),
    ('''        if(Raise<.01)return;
        const FVector Goal=Foot+FVector::UpVector*FMath::Min(32.,Raise)*Weight;''','''        if(Raise<.01&&Motion.Shuffle<.001f)return;
        FVector Goal=Foot+FVector::UpVector*FMath::Clamp(Raise,0.,32.)*Weight;
        FQuat Sole=Ankle.GetRotation();
        if(Motion.Shuffle>.001f){
            // Foot phase travels by one pi per 44 cm. During contact, retreat
            // at precisely the component speed. Recover with matched end slopes.
            double Side=N==9?1.:-1.;
            double U=FMath::Fmod(Motion.FootPhase/(2.*UE_DOUBLE_PI)+(N==9?.5:0.),1.);
            constexpr double Stance=.34;
            double Swing=FMath::Clamp((U-Stance)/(1.-Stance),0.,1.);
            double Along=88.*(Stance*.5-U+Swing*Swing*(3.-2.*Swing));
            double Lift=FMath::Sin(UE_DOUBLE_PI*Swing);
            // Stagger feet fore and aft as they pass. Keep the support knee
            // on its own side of the body, even when direction is reversed.
            double Lateral=FMath::Max(5.,21.5+Side*Along*Motion.FootY);
            FVector Step(Along*Motion.FootX-Side*7.,Side*Lateral,11.65+9.*Lift*Lift);
            Goal=FMath::Lerp(Goal,Step,double(Motion.Shuffle));
            FQuat Flat=FQuat(FVector::UpVector,.11*Side+.19*Motion.FootY);
            Sole=FQuat::Slerp(Sole,Flat,double(Motion.Shuffle)).GetNormalized();
        }'''),
    ('        if(Pole.SizeSquared()<1.)Pole=Parent.GetUnitAxis(EAxis::X);', '''        if(Pole.SizeSquared()<1.)Pole=Parent.GetUnitAxis(EAxis::X);
        if(Motion.Shuffle>.001f)Pole=FMath::Lerp(Pole.GetSafeNormal(),FVector(1.,N==9?.19:-.19,0.),double(Motion.Shuffle));'''),
    ('Local(N+2).SetRotation(Ankle.GetRelativeTransform(Lower).GetRotation().GetNormalized());','Local(N+2).SetRotation((Lower.GetRotation().Inverse()*Sole).GetNormalized());'),
    ('            if(!Motion.NoRightLeg)FloorLeg', '''            if(Motion.Shuffle>.001f){
                auto& Root=Out.Pose[FCompactPoseBoneIndex(1)];
                FVector P=Root.GetLocation();
                P.Z=FMath::Lerp(P.Z,79.8+1.45*FMath::Cos(2.*Motion.FootPhase),double(Motion.Shuffle));
                P.Y=FMath::Lerp(P.Y,-2.7*FMath::Sin(Motion.FootPhase),double(Motion.Shuffle));
                Root.SetLocation(P);
            }
            if(!Motion.NoRightLeg)FloorLeg'''))


patch('ArenaLocks.cpp',('    FVector3f Offset=','''    FVector3f Trail=FVector3f::ZeroVector;
    FVector3f Offset='''),
    ('if(Reset)M.Offset=M.Speed=FVector3f::ZeroVector;','if(Reset)M.Offset=M.Speed=M.Trail=FVector3f::ZeroVector;'),
    ('*498.f-M.Speed*26.f','*435.f-M.Speed*31.f'),
    ('        Left-=S;','        M.Trail+=(M.Offset-M.Trail)*(1.f-FMath::Exp(-S*14.f));\n        Left-=S;'),
    ('''        float Phase=.032f*i+4.5f*Clock;
        FVector3f Drift=M.Offset+FVector3f(.078f*FMath::Sin(Phase),.059f*FMath::Cos(Phase),0);''','''        // Neighbouring locks share gusts in scalp space. Weight by the
        // root-to-tip length, so the short fringe settles before the nape.
        const FVector3f Root=M.Rest[i];
        float Wave=Root.Y*.20f+Root.Z*.11f+Root.X*.07f;
        float Length=FMath::Clamp((M.Rest[i+ArenaGuideNodes-1]-Root).Size()/13.f,.28f,1.24f);
        float Phase=Wave+Clock*3.7f;
        FVector3f Drift=FMath::Lerp(M.Offset,M.Trail,.52f+.33f*FMath::Sin(Wave))*Length;
        Drift+=FVector3f(.048f*FMath::Sin(Phase),.065f*FMath::Cos(Phase),0)*Length;'''))
patch('ArenaMode.cpp',
    ('    bool InputTest=GateTest||ViewTest||','''    bool FootStudy=FParse::Param(FCommandLine::Get(),TEXT("ArenaFootStudy"));
    bool InputTest=FootStudy||GateTest||ViewTest||'''),
    ('        if(GateTest){','''        if(FootStudy){
            Pulse(EKeys::Enter,20);
            if(CheckFrame==30){
                Duel.a.p={0,0};Duel.b.p={7,0};Duel.b.root=100;Duel.think=100;
                Duel.yaw=0;Duel.a.face={1,0};
                Duel.climate.forced=Climate::Clear;
            }
            Pulse(EKeys::F,40,195);
            Pulse(EKeys::D,55,78);Pulse(EKeys::A,143,78);
            Pulse(EKeys::W,246,30);Pulse(EKeys::LeftMouseButton,256,12);
            if(CheckFrame==307){
                UE_LOG(LogTemp,Display,TEXT("ARENA_FEET_END"));
                FPlatformMisc::RequestExit(false);
            }
            return;
        }
        if(GateTest){'''.replace('Climate::Clear','Sand::Climate::Clear')),
    ('ViewTest=false,GateTest=false;', 'ViewTest=false,GateTest=false,FootStudy=false;'),
    ('if((Runtime->InputTest&&!Runtime->ViewTest&&!Runtime->GateTest)', 'if((Runtime->InputTest&&!Runtime->ViewTest&&!Runtime->GateTest&&!Runtime->FootStudy)'),
    ('Runtime->Duel.playerView&&!Runtime->ViewTest;', 'Runtime->Duel.playerView&&!Runtime->ViewTest&&!Runtime->FootStudy;'),
    ('    Hero.Update(GetWorld(),Game.a,', '''#if !UE_BUILD_SHIPPING
    if(Runtime->FootStudy&&Hero.Skin&&Runtime->CheckFrame>=35){
        const FVector R=Hero.Skin->GetSocketLocation("foot_r"),L=Hero.Skin->GetSocketLocation("foot_l");
        const auto& M=Hero.Pose->Motion;
        UE_LOG(LogTemp,Display,TEXT("PLANT n=%d w=%.3f phase=%.4f rx=%.2f ry=%.2f rz=%.2f lx=%.2f ly=%.2f lz=%.2f base=%.2f"),
           Runtime->CheckFrame,M.Shuffle,M.FootPhase,R.X,R.Y,R.Z,L.X,L.Y,L.Z,Hero.Skin->GetComponentLocation().Y);
    }
#endif
    Hero.Update(GetWorld(),Game.a,'''),
    ('    Rival.Update(GetWorld(),Game.b,','''#if !UE_BUILD_SHIPPING
    if(Runtime->FootStudy&&FParse::Param(FCommandLine::Get(),TEXT("OriginalFeet")))Hero.Pose->Motion.Shuffle=0;
#endif
    Rival.Update(GetWorld(),Game.b,'''),
    ('        if(Runtime->GateTest){','''        if(Runtime->FootStudy){
            const int N=Runtime->CheckFrame;
            if(N<238){
                const FVector P=WorldPoint(Game.a.p);
                Eye=P+FVector(252,146,79);Aim=P+FVector(0,0,93);Lens=67;
            }
            for(int Shot:{45,74,79,84,89,94,99,104,166,188,211,232,268,280}){
                if(N==Shot)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Plant%d.png"),N),false,false);
            }
        }
        if(Runtime->GateTest){'''))


# Keep gold low sun on the stone, allow the sky fill to separate the upper tiers.
patch('Squall.inl',('FLinearColor(1,.76f,.51f)','FLinearColor(1,.866f,.725f)'),
    ('.025f+.054f*Storm','.0095f+.0695f*Storm'))
patch('Forum.inl', ('Bounce->SetIntensity(2.75f);','Bounce->SetIntensity(2.32f);'),
    ('Mist->SetFogDensity(.018f);','Mist->SetFogDensity(.0095f);'),
    ('Mist->SetStartDistance(1100);','Mist->SetStartDistance(2100);'),
    ('Sun->SetVolumetricScatteringIntensity(1.5f);','Sun->SetVolumetricScatteringIntensity(.95f);'))


shutil.copyfile(Path(__file__).with_name("Footfalls.inl"),dst/'Footfalls.inl')
patch("Duel.h", ('int steps=0,swishes=0','int rightStep=0,steps=0,swishes=0'))
patch("CloseFoley.h",('int foot=int(f.step*2/Tau)&1;', 'int foot=(g.rightStep>>i)&1;'))
patch("ArenaMode.cpp",('    FPerformer Hero, Rival;', '''#include "Footfalls.inl"
    FFootfalls Footfalls[2];
    FPerformer Hero, Rival;'''),
    ('    Rival.Skin->GetOwner()->SetActorHiddenInGame(Runtime->Title);', '''    Runtime->Footfalls[0].Update(Game,Hero.Skin,0,Dt);
    Runtime->Footfalls[1].Update(Game,Rival.Skin,1,Dt);
    Rival.Skin->GetOwner()->SetActorHiddenInGame(Runtime->Title);'''),
    ('if(Game.steps||Game.contacts||Game.swishes)','if(Game.steps||Game.contacts||Game.swishes)'),
    ('FOL frame=%d steps=%d cut=%d contact=%d block=%d issued=%u','FOL frame=%d steps=%d cut=%d contact=%d block=%d issued=%u right=%d'),
    ('Game.blocks,Trace.issued);','Game.blocks,Trace.issued,Game.rightStep);'))


# The first metal edge can cross a shield while 0.48 s of animation remain.
# Trigger the cut during approach. Leave the gameplay contact test intact.
patch('Duel.h',
    ('int rightStep=0,steps=0','float strikeSpeed[2]={0,0};\n    int rightStep=0,steps=0'),
    ('contacts|=ear;', 'contacts|=ear;\n            strikeSpeed[ear==1?0:1]=sample?sample->velocity:7.f+6.f*f.force;'),
    ('''        if(old>.38f && f.swing<=.38f){
            sounds|=Whoosh;swishes|=(&f==&a?1:2);''','''        const float accent=fminf(f.wind+.38f,.595f);
        if(old>=accent&&f.swing<accent&&f.move!=Bash&&f.move!=Net)swishes|=(&f==&a?1:2);
        if(old>.38f && f.swing<=.38f){
            sounds|=Whoosh;'''))
patch("CloseFoley.h",
    ('float cursor=0,rate=0,ampL=0,ampR=0,filter=0,history=0;', '''float cursor=0,rate=0,ampL=0,ampR=0,filter=0,history=0;
        int delay=0,elapsed=0;'''),
    ('''        *use={id,-delay*Rate,speed*(.965f+.07f*jitter.roll()),
              gain*sqrtf(1-pan),gain*sqrtf(1+pan),clarity,0};''','''        // Align on the physical transient, not the leading handle noise.
        int trim=0;
        if(id==16||id==17)trim=(id==16?150:193)-(pan==0?0:65);
        if(id>=18&&id<=20)trim=id==20?62:82;
        if(id==24)trim=18;
        if(id==25)trim=104;
        if(id==27)trim=85;
        *use={id,float(trim*48),speed*(.965f+.07f*jitter.roll()),
              gain*sqrtf(1-pan),gain*sqrtf(1+pan),clarity,0,int(delay*Rate),0};'''),
    ('float weight=i?fmaxf(.55f,gain):1;', '''float weight=(i?fmaxf(.55f,gain):1)*(.44f+.61f*sqrtf(cap(g.strikeSpeed[i]/15.f)));'''),
    ('if(v.id<0)continue;', 'if(v.id<0)continue;\n                    if(v.delay>0){--v.delay;continue;}'),
    ('l+=v.history*v.ampL;r+=v.history*v.ampR;', '''float env=cap(++v.elapsed/64.f);
                    if(v.id>=21&&v.id<=23)env*=cap((9600.f-v.elapsed)/3500.f);
                    l+=v.history*v.ampL*env;r+=v.history*v.ampR*env;'''))


# The two lengths originally lived in a static helper. The proxy has sequence
# pointers A and B, so use explicit segment names in the instance method.
import re
path=dst/'CastMotion.cpp'
code=path.read_text(encoding='utf8')
before,tail=code.split('    void FloorLeg(',1)
solver,after=tail.split('    virtual bool Evaluate(',1)
solver=re.sub(r'\bA\b','ThighLength',solver)
solver=re.sub(r'\bB\b','ShinLength',solver)
path.write_text(before+'    void FloorLeg('+solver+'    virtual bool Evaluate('+after,encoding='utf8',newline='\n')


patch("Duel.h",
    ('    bool infantryLance=false;', '''    bool infantryLance=false,exertion=false;
    float fatigueAtRelease=0,catchBreath=0;'''),
    ('        trauma.step(dt,prone());','''        catchBreath=fmaxf(0,catchBreath-dt);
        trauma.step(dt,prone());'''),
    ('else if(!held && !swing && !dodge)breath=cap(breath+dt*18,0,100);','''else if(!held && !swing && !dodge && !catchBreath){
            float recovery=exertion?(block?12.f:speed>4.f?11.f:22.f):18.f;
            breath=cap(breath+dt*recovery,0,100);
        }'''),
    ('        ++swingId;move=action;', '''        if(exertion){
            // Both fighters pay on commitment, even on a miss. Keep a reserve
            // separate from lung damage so a healthy fighter cannot suffocate.
            float effort=(action==Bash?10.f:action==Thrust?12.f:14.f)+charge*8.f;
            if(weapon)effort+=2.f;
            fatigueAtRelease=cap((59.f-breath)/49.f);
            breath=fmaxf(fminf(breath,5.f),breath-effort);
            catchBreath=.49f;
        }
        ++swingId;move=action;'''),
    ('        swing=wind+.38f;cool=swing+(npc?.55f:.06f);','''        wind+=.13f*fatigueAtRelease;
        swing=wind+.38f;cool=swing+(npc?.55f:.06f)+.165f*fatigueAtRelease;'''),
    ('a.skill=.71f;b.skill=opponents[style()].skill;', 'a.exertion=b.exertion=true;\n            a.skill=.71f;b.skill=opponents[style()].skill;'),
    ('float d=t.receive(f.move,zone,f.power*effect,f.force,frontal,', '''effect*=1-.44f*f.fatigueAtRelease;
            float d=t.receive(f.move,zone,f.power*effect,f.force,frontal,'''),
    ('f.interrupt();f.stun=.84f;f.cool=.9f;', '''f.interrupt();f.stun=.84f;f.cool=.9f;
                if(t.exertion&&!t.lung)t.breath=cap(t.breath+8.f,0,100);'''))
patch("RivalPlan.inl",
    ('b.wind=(counter&&rank==1?', 'b.wind=.13f*b.fatigueAtRelease+(counter&&rank==1?'),
    ('b.cool=b.swing+recovery();','b.cool=b.swing+recovery()+.165f*b.fatigueAtRelease;'),
    ('if(!counter&&shield&&rank>=2&&(switchGuard||rush||', '''if(shield&&rank>=2&&repeated&&!b.cool&&!g.readCooldown&&
           g.countered<=0&&distance<reach+.32f&&roll<.32f+.25f*pressure){
            // The last two releases went to the same area. Show the covered
            // line, then respond. A change of line can bypass the actual mesh.
            b.guardZone=previous;b.block=true;
            defend=.235f;reply=.94f;g.think=.24f;
            ++answers;++guards;
            return;
        }
        if(!counter&&shield&&rank>=2&&(switchGuard||rush||'''))
