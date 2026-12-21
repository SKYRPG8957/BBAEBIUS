// Sweep calibration only. Uses real hand sockets and the same live collision
// path as play. Do not inject hit results or force contact with a damage call.
bool BladeStudy=FParse::Param(FCommandLine::Get(),TEXT("ArenaBladeStudy"));
int BladeKeys(){
    using namespace Sand;
    Title=false;Entrance=Intro=0;
    int N=CheckFrame++, Trial=N/73,Frame=N%73;
    auto& G=Duel;
    if(!Frame){
        if(Trial==24){
            UE_LOG(LogTemp,Display,TEXT("STUDY_END cases=%d"),Trial);
            FPlatformMisc::RequestExit(false);
            return 0;
        }
        G.level=Trial>=16?4:1;
        G.climate.forced=Climate::Clear;G.round();G.yaw=G.horseYaw=0;
        G.a.p={0,0};G.a.face={1,0};
        float Range=Trial>=16?1.95f:Trial%8>=4?1.54f:1.98f;
        G.b.p={Range,0};G.b.face={-1,0};G.b.root=90;G.think=98;
        G.a.target=Trial%4;
        G.a.cool=G.a.stun=0;
        G.b.hp=G.b.maxHp=400;
        G.a.skill=.85f;
        UE_LOG(LogTemp,Display,TEXT("TRIAL id=%d target=%d far=%d mount=%d"),Trial,G.a.target,Range>1.7,int(G.a.mounted));
    }
    if(Frame==16){
        G.a.start((Trial>=8&&Trial<16)||Trial>=20?Thrust:Slash,.18f,false);
    }
    if(Frame==60){
        UE_LOG(LogTemp,Display,TEXT("TRIAL_RESULT id=%d contact=%d selected=%d region=%d bone=%d lost=%.2f"),
            Trial,int(G.a.connected),G.a.target,G.b.lastZone,G.b.lastBone,G.b.maxHp-G.b.hp);
    }
    if(Frame==26||Frame==29)
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/
            FString::Printf(TEXT("Blade%d_%d.png"),Trial,Frame),false,false);
    return 0;
}
void ReadBlade(){
    if(!BladeStudy||Duel.a.swing<.19f||Duel.a.swing>.53f)return;
    FVector Tip=Hero.Sword->GetComponentLocation()+Hero.Sword->GetUpVector()*(Hero.RidingArmed?100.*Sand::LanceTip:114.);
    FVector Handle=Hero.Sword->GetComponentLocation();
    FVector Target=Rival.Skin->GetSocketLocation("head");
    UE_LOG(LogTemp,Display,TEXT("PROFILE t=%.3f dist=%.2f base=(%.0f,%.0f,%.0f) tip=(%.0f,%.0f,%.0f) head=(%.0f,%.0f,%.0f)"),
        Duel.a.swing,Duel.distance(),Handle.X,Handle.Y,Handle.Z,Tip.X,Tip.Y,Tip.Z,Target.X,Target.Y,Target.Z);
}

