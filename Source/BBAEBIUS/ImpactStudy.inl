// Development-only Chaos studies. Each scenario requests incapacitation
// from a different normal animation. No test position is written to a body.
bool ImpactStudy=FParse::Param(FCommandLine::Get(),TEXT("ArenaImpactStudy"));
static constexpr int ImpactSpan=282;
int ImpactKeys(){
    using namespace Sand;
    Title=false;Entrance=Intro=0;
    int N=CheckFrame++,Trial=N/ImpactSpan,Frame=N%ImpactSpan;
    auto& G=Duel;
    if(Trial>=8){
        UE_LOG(LogTemp,Display,TEXT("IMPACT_STUDY_END trials=%d"),Trial);
        FPlatformMisc::RequestExit(false);
        return 0;
    }
    if(Frame==0){
        G.level=Trial==7?4:1;
        G.climate.forced=Trial==5?Climate::Storm:Climate::Clear;
        G.round();G.yaw=G.horseYaw=0;
        G.a.p={0,0,0};G.a.face={1,0,0};
        G.b.p={49,17};G.b.root=90;G.think=99;
    }
    if(Frame==25&&Trial==6){
        G.a.push={.71f,.71f,0};
        G.a.topple(.68f);
    }
    if(Frame==41){
        const V Push[]={{1,0},{-1,0},{0,1},{0,-1},{-1,0},{-.8f,.6f},{.71f,.71f},{.4f,.92f}};
        constexpr int Bones[]={2,4,7,14,10,17,2,2};
        G.a.lastZone=Trial==1?Head:Trial==4||Trial==5?Leg:Trial==2||Trial==3?Arm:Chest;
        G.a.lastBone=Bones[Trial];
        G.a.push=Push[Trial];
        G.a.trauma.arrival=G.a.stride*G.a.speed;
        G.a.trauma.kick=Trial==7?1.23f:1.08f;
        G.a.finish(Condition::Incapacitated);
    }
    if(Frame==39||Frame==46||Frame==60||Frame==81||Frame==118||Frame==155||Frame==276){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/
            FString::Printf(TEXT("Impact%d_%03d.png"),Trial,Frame),false,false);
    }
    if(Frame>=41)return 0;
    if(Trial==3)return Guard;
    if(Trial==4||Trial==5||Trial==7)return Sand::Forward;
    if(Trial==2&&Frame==25)return Light;
    return 0;
}

void ReadImpact(FVector& Eye,FVector& Aim,float& Lens){
    int N=CheckFrame-1,Trial=N/ImpactSpan,Frame=N%ImpactSpan;
    if(Trial>=8)return;
    auto* Body=Hero.Skin;
    const FVector Hip=Body->GetSocketLocation("pelvis");
    Aim=Hip+FVector(10,0,12);Aim.Z=FMath::Max(Aim.Z,46.);
    Eye=Aim+FVector(186,Trial%2?435.:-435.,137);
    Lens=44;
    if(Trial==7&&Frame>=39){
        const FVector Horse=Steed.Horse->GetComponentLocation();
        const FVector Diff=Steed.Horse->GetComponentQuat().UnrotateVector(Hip-Horse);
        UE_LOG(LogTemp,Display,TEXT("RUNOUT frame=%d saddle_z=%.1f ahead=%.1f side=%.1f gap_cm=%.1f speed=%.2f"),
            Frame,Hip.Z,Diff.Y,-Diff.X,FVector::Dist2D(Hip,Horse),Duel.loose.speed);
    }
    if(Frame<41||!Hero.Fallen)return;
    double MaxSpeed=0,Lowest=10000;
    int Active=0;
    for(const auto& Link:Hero.Momentum.Links){
        auto* Part=Body->GetBodyInstance(Link.Name);
        if(!Part||!Part->IsInstanceSimulatingPhysics())continue;
        double Speed=Part->GetUnrealWorldVelocity().Length();
        FVector P=Part->GetUnrealWorldTransform().GetLocation();
        if(P.ContainsNaN()||!FMath::IsFinite(Speed)){
            UE_LOG(LogTemp,Error,TEXT("Invalid simulated body %s"),*Link.Name.ToString());
            continue;
        }
        Lowest=FMath::Min(Lowest,P.Z);
        MaxSpeed=FMath::Max(MaxSpeed,Speed);Active++;
    }
    auto Angle=[&](const char* Parent,const char* Child,FVector Axis){
        const FQuat A=Body->GetSocketQuaternion(Parent);
        const FQuat B=Body->GetSocketQuaternion(Child);
        const FQuat Q=A.Inverse()*B;
        double Along=Axis.X*Q.X+Axis.Y*Q.Y+Axis.Z*Q.Z;
        return FMath::UnwindDegrees(2.*FMath::RadiansToDegrees(FMath::Atan2(Along,Q.W)));
    };
    double R=Angle("thigh_r","calf_r",KneeLimit.Axis(true));
    double L=Angle("thigh_l","calf_l",KneeLimit.Axis(false));
    double U=Angle("upperarm_r","lowerarm_r",ElbowLimit.Axis(true));
    double V=Angle("upperarm_l","lowerarm_l",ElbowLimit.Axis(false));
    UE_LOG(LogTemp,Display,TEXT("FALL_SAMPLE id=%d t=%d active=%d hip=%.1f low=%.1f cm_s=%.1f knees=%.1f,%.1f elbows=%.1f,%.1f"),
        Trial,Frame-41,Active,Hip.Z,Lowest,MaxSpeed,R,L,U,V);
}
