"""First person uses the actual right hand, sword, shield and contact rig."""
from pathlib import Path
import shutil,sys
src,dst=[Path(x)/'Source/BBAEBIUS' for x in sys.argv[1:]]
if src.resolve()==dst.resolve():raise ValueError('Need separate snapshots')
shutil.copytree(src,dst,dirs_exist_ok=True)
def patch(name,old,new):
    path=dst/name
    code=path.read_text(encoding='utf8')
    assert code.count(old)==1,old
    path.write_text(code.replace(old,new),encoding='utf8',newline='\n')
host='ArenaMode.cpp'
patch('Recorded.h','float InheritArms=0;','float InheritArms=0,HighGrip=0;')
patch('FieldCamera.inl','Height=158.f;', 'Height=158.f,Grip=0.f;')
patch('FieldCamera.inl','Base.Z+Height+5.f)+Body*16.+Ray*6.', 'Base.Z+Height+4.f)+Body*10.+Ray*2.')
patch(host,'    Rival.Update(GetWorld(),Game.b,', '''    // Move the real grip into sight at rest. Yield to the attack pose,
    // to the captured fall and to the original mounted reach.
    auto& HandHeight=Runtime->Director.Grip;
    const bool Raised=Game.firstView&&!Runtime->Title&&!Game.a.mounted&&!Hero.Fallen&&
        !Game.a.prone()&&!Game.a.disarmed&&!Game.a.knock&&!Game.a.stun;
    HandHeight=FMath::FInterpConstantTo(HandHeight,Raised?1.f:0.f,Dt,6.f);
    if(Hero.Pose&&!Hero.Fallen&&!Game.a.mounted)
        Hero.Pose->Motion.HighGrip=HandHeight;
    Rival.Update(GetWorld(),Game.b,''')
patch('CastMotion.cpp','            Reach(Out,6,FVector(31,36,103),Ready,1);','''            const double High=Motion.HighGrip;
            Reach(Out,6,FMath::Lerp(FVector(31,36,103),FVector(54,26,143),High),Ready,1);''')
patch('Armory.inl','    if(RidingArmed)Axis=Front*.61', '''    if(!RidingArmed&&Pose->Motion.HighGrip>0)
        Axis=FMath::Lerp(Axis,Front*.93-Side*.04+Up*.31,double(Pose->Motion.HighGrip*Pose->Stride));
    if(RidingArmed)Axis=Front*.61''')
patch(host,'    bool FootStudy=GuardStudy||','''    bool HandStudy=FParse::Param(FCommandLine::Get(),TEXT("ArenaHandStudy"));
    bool FootStudy=HandStudy||GuardStudy||''')
patch(host,'            if(GuardStudy){','''            if(HandStudy){
                Pulse(EKeys::V,30);
                if(CheckFrame==35||CheckFrame==153||CheckFrame==269){
                    Duel.level=1;Duel.round();Duel.climate.forced=Sand::Climate::Clear;
                    Duel.a.p={0,0};Duel.a.face={1,0};Duel.a.cool=Duel.a.stun=0;
                    Duel.b.p={CheckFrame==35?1.54f:1.43f,0};Duel.b.face={-1,0};
                    Duel.b.root=90;Duel.think=98;Duel.yaw=0;Duel.elevation=0;
                    Duel.b.target=Sand::Chest;
                }
                if(CheckFrame==63)Duel.b.start(Sand::Thrust,.18f,true);
                Pulse(EKeys::F,77,44);
                Pulse(EKeys::LeftMouseButton,177,10);
                Pulse(EKeys::D,292,42);
                if(CheckFrame==311)Duel.rotateView(.31f,.40f);
                if(CheckFrame==337)Duel.rotateView(-.31f,-.40f);
                if(CheckFrame==366){
                    UE_LOG(LogTemp,Display,TEXT("ARENA_HAND_END"));
                    FPlatformMisc::RequestExit(false);
                }
                return;
            }
            if(GuardStudy){''')
patch(host,'        }else if(Runtime->GuardStudy){','''        }else if(Runtime->HandStudy){
            const int N=Runtime->CheckFrame;
            for(int At:{52,73,82,91,96,113,135,170,184,194,201,209,218,229,252,306,322,355}){
                if(N!=At)continue;
                const auto Basis=FRotationMatrix::MakeFromX(Aim-Eye);
                const auto Hand=Basis.InverseTransformVector(Hero.Skin->GetSocketLocation("hand_r")-Eye);
                const auto Hilt=Basis.InverseTransformVector(Hero.Sword->GetComponentLocation()-Eye);
                UE_LOG(LogTemp,Display,TEXT("HAND frame=%d eyes=%d locked=%d guard=%d swing=%.3f yaw=%.3f pitch=%.3f depth=%.2f side=%.2f up=%.2f error=%.2f"),
                    N,int(Eyes),int(Game.focused),int(Game.a.block),Game.a.swing,Game.yaw,Game.elevation,
                    Hand.X,Hand.Y,Hand.Z,(Hilt-Hand).Size());
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Hand%d.png"),N),false,false);
            }
        }else if(Runtime->GuardStudy){''')

