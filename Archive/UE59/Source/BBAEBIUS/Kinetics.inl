// Offscreen inspection rig. Included by FArenaRuntime in non-shipping builds.
// Deliberately separates forced start states from contacts resolved in play.
bool Kinetics=FParse::Param(FCommandLine::Get(),TEXT("ArenaKinetics"));
int KineticKeys(){
    using namespace Sand;
    Title=false;Entrance=Intro=0;
    int N=CheckFrame++;
    int Scene=N/165, Frame=N%165;
    auto& G=Duel;
    if(Frame==0){
        G.level=1;G.climate.forced=Climate::Clear;
        G.round();G.yaw=0;G.a.p={0,0};G.a.face={1,0};
        G.b.p={6,0};G.b.face={-1,0};G.b.root=90;G.think=98;
        G.a.skill=.85f;G.b.skill=.91f;
        G.b.hp=G.b.maxHp=600;
        if(Scene==5){G.b.p={3.3f,0};}
        if(Scene==6){G.b.p={2.12f,0};}
        if(Scene==7){G.b.p={2.24f,0};}
    }
    if(Frame==20){
        if(Scene<5){
            V Direction[]={{1,0},{-1,0},{0,1},{0,-1},{1,0}};
            G.a.push=Direction[Scene];
            if(Scene==4)G.a.speed=4.8f;
            G.a.topple(.69f);
        }
        if(Scene==5){
            G.a.push={1,0};
            G.a.loseFoot(true);
        }
        if(Scene==6){
            G.a.push={1,0};
            G.a.trauma.limp=.72f;
        }
        if(Scene==7){
            G.a.injury[Leg]=1;
            G.a.receive(Slash,Leg,1,1);
        }
        if(Scene==8){
            G.a.push={-1,.6f};G.a.finish(Condition::Incapacitated);
        }
    }
    if(Scene==9){
        UE_LOG(LogTemp,Display,TEXT("KINETICS_END frames=%d"),N);
        FPlatformMisc::RequestExit(false);
        return 0;
    }
    for(int Moment:{18,35,47,55,70,89,110,123,139,156})
        if(Frame==Moment)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/
            FString::Printf(TEXT("Study%d_%03d.png"),Scene,Frame),false,false);
    if(Scene==5||Scene==7)
        return Frame==129?Light:Frame>70&&Frame<128?Sand::Forward:0;
    if(Scene==6){
        if(Frame==25||Frame==68||Frame==111)return Light;
        return 0;
    }
    return 0;
}
void KineticReadout(){
    if(!Kinetics)return;
    auto* Mesh=Hero.Skin;
    auto Z=[&](FName Bone){return Mesh->GetSocketLocation(Bone).Z;};
    FVector Hand=Mesh->GetSocketLocation("hand_r");
    UE_LOG(LogTemp,Display,TEXT("MEASURE n=%d hip=%.1f head=%.1f l=%.1f r=%.1f wrist=%.1f other=%.1f elbow=%.1f height=%.1f pos=%.1f clip=%d amount=%.3f"),
        CheckFrame-1,Z("pelvis"),Z("head"),Z("foot_l"),Z("foot_r"),Hand.Z,Z("hand_l"),Z("lowerarm_r"),
        (Hero.Sword->GetComponentLocation()+Hero.Sword->GetUpVector()*114).Z,Hand.X-100*Duel.a.p.x,
        int(Hero.Pose->Motion.Clip),Hero.Pose->Motion.Strength);
}

