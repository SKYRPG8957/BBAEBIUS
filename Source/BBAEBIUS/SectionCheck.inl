// Deterministic presentation fixture. These are injected contacts; the
// separate DirectionTest exercises actual weapon sweeps and camera input.
bool SectionTest=FParse::Param(FCommandLine::Get(),TEXT("ArenaSectionTest"));
int SectionFailures=0;
static constexpr int SliceFrames=99,SliceCases=7;
static constexpr int SectionBones[SliceCases]={8,14,10,18,2,2,13};
int SectionKeys(){
    using namespace Sand;
    const int Case=CheckFrame/SliceFrames,N=CheckFrame%SliceFrames;
    if(Case==SliceCases){
        UE_LOG(LogTemp,Display,TEXT("ARENA_SECTIONS_END cases=%d failures=%d"),Case,SectionFailures);
        FPlatformMisc::RequestExitWithStatus(false,SectionFailures?5:0);
        return 0;
    }
    ++CheckFrame;Title=false;Paused=false;Intro=0;
    if(!N){
        Duel.restart();Duel.focused=true;
        Duel.a.p={-3.3f,0,0};Duel.b.p={0,0,0};
        Duel.a.face={1,0,0};Duel.b.face={-1,0,0};
        Duel.b.hp=Duel.b.maxHp=150;Duel.b.armor=0;Duel.b.block=false;
    }
    Duel.scriptedOpponent=true;Duel.think=120;
    if(N==26){
        auto& Target=Duel.b;
        const int Bone=SectionBones[Case];
        const int Zone=Case==2||Case==3?Leg:Case==4||Case==5?Chest:Arm;
        const bool Right=Bone>=6&&Bone<=11;
        if(Case==4||Case==5)Target.hp=2;
        Target.injury[Zone]=Target.rightArmInjury=Target.remainingLegInjury=1.4f;
        Target.push={.98f,.18f,0};
        Contact C;
        C.bone=Bone;C.zone=Zone;C.right=Right;C.foot=Bone==18;
        C.time=.32f;C.velocity=10;C.closing=9;C.relative={6.f,8.f,0};
        C.normal={-1,0,0};C.plane=V{.24f,.08f,-1}.unit();
        C.along=Case==4?.14f:Case==5?.78f:Case==1?.64f:.45f;
        C.point=FFallingWeapon::Point(Rival.Skin->GetSocketLocation(Rival.Skin->GetBoneName(Bone)));
        const int Action=Case==5?Smash:Slash;
        const float Depth=Target.receive(Action,Zone,1.75f,.94f,false,int(Right),C.foot,.94f);
        Target.touches[Target.touchSerial%Fighter::TouchCount].measured=C;
        if(C.foot)Target.loseFoot(Right,true);
        Target.rememberCut(C,.94f);
        if(Depth<=.68f||bool(Target.cuts[CutPlane::slot(Zone,Right)].bone)!=(Case!=5))++SectionFailures;
        Duel.detach(Target,Target.push);
        Duel.contact(Target);
    }
    return 0;
}
void SectionView(FVector& Eye,FVector& Aim,float& Lens,FPostProcessSettings& Post){
    if(CheckFrame<1||CheckFrame>SliceFrames*SliceCases||!Rival.Skin)return;
    const int Case=(CheckFrame-1)/SliceFrames,N=(CheckFrame-1)%SliceFrames;
    const bool Lower=Case==2||Case==3,Body=Case==4||Case==5;
    const auto Joint=Rival.Skin->GetBoneName(SectionBones[Case]);
    const int Sign=Case==0||Case==2?-1:1;
    Aim=Rival.Skin->GetSocketLocation(Joint);
    Aim.Z=FMath::Clamp(Aim.Z,27.,122.);
    if(Body)Aim.Z=85;
    Eye=Aim+FVector(Body?-221:-126,Sign*(Body?228:136),Lower?33:16);
    Lens=Body?66:55;
    Post.DepthOfFieldFocalDistance=(Eye-Aim).Length();Post.DepthOfFieldFstop=14;
    if(N==40){
        const int Expected=Case==5?0:1;
        if(Rival.Pieces!=Expected)++SectionFailures;
        if(Case==5&&(Rival.Fallen||Rival.Pose->Collapse.drop<1))++SectionFailures;
    }
    if(N==58&&Body){
        if(!Rival.Fallen)++SectionFailures;
        UE_LOG(LogTemp,Display,TEXT("ARENA_FALL_DONE case=%d fallen=%d"),Case,int(Rival.Fallen));
    }
    if(N==23||N==30||N==40||N==60||N==83){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(
            TEXT("Section%02d-%02d.png"),Case,N),false,false);
    }
}
