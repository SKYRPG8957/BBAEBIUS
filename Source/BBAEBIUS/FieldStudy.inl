// Packaged QA. The simulation and animation continue while a fixed camera
// observes the actual footprints, horse balance and local audience response.
bool FieldStudy=FParse::Param(FCommandLine::Get(),TEXT("ArenaFieldStudy"));
float MaxSole=0,MeanSole=0;
int TreadSamples=0;
float MinSeat=1000,MaxSeat=-1000;
void MeasureFeet(const FTreadPose& Visible){
    // Compare graded ankle transforms (including foot rotation) with the
    // currently visible, skinned tread. Ignore the mount transition.
    const int Frame=(CheckFrame-1)%204;
    if(Frame<20)return;
    const FVector Hip=Hero.Skin->GetSocketTransform("pelvis",RTS_Component).GetLocation();
    const float Height=float(Hip.Z)-Visible.Support.seat.up-95.7f;
    MinSeat=FMath::Min(MinSeat,Height);
    MaxSeat=FMath::Max(MaxSeat,Height);
    for(int I=0;I<2;I++){
        auto Joint=Hero.Skin->GetSocketTransform(I?"foot_l":"foot_r",RTS_Component);
        FVector Ball=Joint.TransformPosition(FTreadPose::Ball());
        float Gap=float((Visible.Bearing[I]-Ball).Length());
        float Sync=float((Visible.Bearing[I]-Hero.Pose->Evaluated.Bearing[I]).Length());
        MaxSole=FMath::Max(Gap,MaxSole);MeanSole+=Gap;TreadSamples++;
        if(Frame==61||Frame==129||Gap>1.1f){
            UE_LOG(LogTemp,Display,TEXT("TREAD frame=%d side=%d gap_cm=%.2f shoe=%s tread=%s skew_cm=%.3f"),
                Frame,I,Gap,*Ball.ToString(),*Visible.Bearing[I].ToString(),Sync);
        }
    }
}
int FieldKeys(){
    using namespace Sand;
    Title=false;Entrance=Intro=0;
    const int N=CheckFrame++;
    constexpr int Span=204;
    const int Scene=N/Span,Frame=N%Span;
    auto& G=Duel;
    if(Frame==0&&Scene){
        const auto& Trail=Footprints.Trail;
        const auto Terrain=G.underfoot(G.a.p);
        UE_LOG(LogTemp,Display,TEXT("FIELD_GAIT scene=%d shoes=%u hooves=%u water=%.3f ice=%.3f distance=%.2f"),
                Scene-1,Trail.soles,Trail.hooves,Terrain.water,Terrain.ice,G.a.p.x);
    }
    if(Scene==4&&Frame==0&&TreadSamples){
        UE_LOG(LogTemp,Display,TEXT("SADDLE_END min_cm=%.2f max_cm=%.2f"),MinSeat,MaxSeat);
        UE_LOG(LogTemp,Display,TEXT("TREAD_END samples=%d mean_cm=%.2f max_cm=%.2f"),
            TreadSamples,MeanSole/TreadSamples,MaxSole);
    }
    if(Scene>=5){
        UE_LOG(LogTemp,Display,TEXT("FIELD_STUDY_END"));
        FPlatformMisc::RequestExit(false);
        return 0;
    }
    if(Frame==0){
        G.level=Scene==3?4:1;
        G.climate.forced=Scene==1||Scene==3?Climate::Storm:Scene==2?Climate::Winter:Climate::Clear;
        G.round();G.yaw=G.horseYaw=0;
        G.a.p={0,0};G.a.face={1,0};
        G.b.p={66,33};G.b.root=60;G.think=99;
        if(Scene==4){G.a.p={-118,0};G.b.p={-116,0};}
    }
    if(Scene==4){
        if(Frame==18)Spectators.celebrate(G.a.p,Spectacle::Reach::Local);
        if(Frame==113)Spectators.wave.emit(CrowdWave::Boo,11,0,CrowdWave::Reach::Local);
    }
    for(int Shot:{12,51,76,101,129,166,193}){
        if(Frame==Shot)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/
            FString::Printf(TEXT("Field%d_%03d.png"),Scene,Frame),false,false);
    }
    if(Scene==4||Frame>=156)return 0;
    return Sand::Forward|(Scene==3&&Frame>106?TurnRight:0);
}

void InspectField(FVector& Eye,FVector& Aim,float& Lens){
    const int Scene=(CheckFrame-1)/204,Frame=(CheckFrame-1)%204;
    FVector P=WorldPoint(Duel.a.p);
    if(Scene==4){
        const double Slide=Frame>107?-201:38;
        Aim=FVector(-12306,Slide,149);
        Eye=FVector(-11980,Slide+72,166);
        Lens=Frame<90?32:52;
    }else{
        FVector Front=WorldPoint(Duel.a.face).GetSafeNormal2D();
        FVector Side=FVector::UpVector^Front;
        Aim=P-Front*(Scene==3?248:112)+FVector(0,0,5);
        Eye=Aim-Front*139+Side*81+FVector(0,0,144);
        Lens=58;
        if(Scene==3 && Frame>106 && Frame<155){
            Aim=P+FVector(0,0,143);
            Eye=Aim+Front*405+Side*244+FVector(0,0,64);
            Lens=46;
        }
    }
}
