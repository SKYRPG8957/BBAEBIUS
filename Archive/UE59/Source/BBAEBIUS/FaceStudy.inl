bool FaceStudy=FParse::Param(FCommandLine::Get(),TEXT("ArenaFaceStudy"));
static constexpr int ExpressionSpan=236;
float EyeMax=0,JawMax=0,HeadMax=0;
int Closures=0;
bool LidDown=false;
int FaceKeys(){
    using namespace Sand;
    Title=false;Entrance=Intro=0;
    const int T=CheckFrame++,I=T/ExpressionSpan,N=T%ExpressionSpan;
    if(N==0&&I>0){
        UE_LOG(LogTemp,Display,TEXT("FACE_RANGE cast=%d closures=%d jaw=%.3f pupil=%.3f yaw=%.2f"),
            I-1,Closures,JawMax,EyeMax,HeadMax);
        Closures=0;EyeMax=JawMax=HeadMax=0;LidDown=false;
    }
    if(I>=6){
        UE_LOG(LogTemp,Display,TEXT("FACE_STUDY_END"));
        FPlatformMisc::RequestExit(false);
        return 0;
    }
    auto& G=Duel;
    if(N==0){
        G.level=FMath::Max(1,I);
        G.climate.forced=Climate::Clear;
        G.round();G.yaw=G.horseYaw=0;
        G.a.mounted=false;G.parkedHorse=false;
        G.a.face={1,0};G.b.face={-1,0};
        G.a.root=G.b.root=60;G.think=90;
    }
    float Look=.81f*sinf((N-22)*.034f)*cap((N-23)*.068f);
    G.a.p=I?V{-5,5*Look}:V{0,0};
    G.b.p=I?V{0,0}:V{5,5*Look};
    Fighter& Face=I?G.b:G.a;
    if(N==146)Face.flash=.11f;
    Face.breath=N>116?16:92;
    return 0;
}
void InspectFaces(FVector& Eye,FVector& Aim,float& Lens){
    int T=CheckFrame-1,I=T/ExpressionSpan,N=T%ExpressionSpan;
    if(I>=6)return;
    auto& F=I?Rival:Hero;
    const auto Head=F.Skin->GetSocketTransform("head");
    double Angle=I?UE_DOUBLE_PI:0;
    const FVector Axis(FMath::Cos(Angle),FMath::Sin(Angle),0);
    Aim=Head.GetLocation()+FVector(0,0,3.1);
    Eye=Aim+Axis*112+(FVector::UpVector^Axis)*(N<175?0.:62.)+FVector(0,0,2);
    Lens=32;
    const auto& P=F.Features;
    bool Blink=P.blinkL>.93f;
    if(Blink&&!LidDown)++Closures;
    if((Blink&&!LidDown)||N==22||N==59||N==148||N==212){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/
            FString::Printf(TEXT("Face%d_%03d.png"),I,N),false,false);
        UE_LOG(LogTemp,Display,TEXT("FACE_FRAME cast=%d frame=%d blink=%.3f jaw=%.3f pupil=%.3f visible=%.3f skin=%d"),
            I,N,P.blinkL,P.jawOpen,P.pupilRight,P.pupilVisibility,int(F.EyeSurface||F.Muscles.Eye));
    }
    LidDown=Blink;
    EyeMax=FMath::Max(EyeMax,FMath::Abs(P.pupilRight));
    JawMax=FMath::Max(JawMax,P.jawOpen);
    HeadMax=FMath::Max(HeadMax,FMath::Abs(F.FaceYaw));
}
