// A real equipped blade and dynamic bone capsules. Only the initial
// positions and a loss of balance are prescribed. Never inject contacts.
bool SpillStudy=FParse::Param(FCommandLine::Get(),TEXT("ArenaSpillStudy"));
int SpillHits=0,SpillFeet=0,SpillBreaks=0,SpillBlocks=0;
static constexpr int SpillDuration=113,SpillCount=27;
int SpillKeys(){
    using namespace Sand;
    Title=false;Entrance=Intro=0;
    const int N=CheckFrame++,Trial=N/SpillDuration,Frame=N%SpillDuration;
    auto& G=Duel;
    if(!Frame){
        if(Trial==SpillCount){
            UE_LOG(LogTemp,Display,TEXT("SPILL_END cases=%d hits=%d feet=%d lost=%d blocked=%d"),
                Trial,SpillHits,SpillFeet,SpillBreaks,SpillBlocks);
            FPlatformMisc::RequestExit(false);
            return 0;
        }
        G.level=1;G.climate.forced=Climate::Clear;G.round();
        G.a.p={};G.a.face={1,0};G.a.skill=.91f;G.yaw=G.horseYaw=0;
        G.b.p={1.12f+.235f*(Trial%3),-.3f+.35f*float((Trial/3)%3)};
        G.b.face=G.b.p.unit()*(-1);
        G.b.skill=.91f;G.b.hp=G.b.maxHp=300;G.b.root=99;G.think=99;
        if(Trial>=18){
            G.b.p={1.17f+.24f*(Trial%3),.52f+.205f*((Trial-18)/3)};
            G.b.face=G.b.p.unit()*(-1);
        }
        if(Trial>=15)G.b.block=true;
    }
    if(Trial>=18&&Frame<70&&!G.b.knock&&G.b.hp>0&&G.b.guard>0){
        G.b.block=true;G.b.guardZone=Leg;G.b.guardTime=.38f;
    }
    if(Frame==18){
        if(Trial>=9&&Trial<15)G.a.speed=4.45f;
        G.a.push=Trial%3==0?V{1,0}:Trial%3==1?V{.94f,.31f}:V{.78f,-.52f};
        G.a.topple(.87f);
        UE_LOG(LogTemp,Display,TEXT("SPILL_BEGIN trial=%d dist=%.3f facing=%d contact=%.3f"),
            Trial,G.distance(),G.a.trauma.orientation,G.a.trauma.contact);
    }
    if(Frame==SpillDuration-1){
        const bool Hit=G.spillSequence[0]>=0;
        const bool Ankle=Hit&&(G.b.lastBone==11||G.b.lastBone==18);
        SpillHits+=Hit;SpillFeet+=Ankle;SpillBreaks+=G.b.ankle;SpillBlocks+=Hit&&G.b.guard<100;
        UE_LOG(LogTemp,Display,TEXT("SPILL_RESULT trial=%d hit=%d bone=%d guard=%.1f hp=%.2f lost=%d"),
            Trial,Hit,G.b.lastBone,G.b.guard,G.b.hp,int(G.b.ankle));
    }
    return 0;
}
void InspectSpill(FVector& Eye,FVector& Aim,float& Lens){
    const int Trial=(CheckFrame-1)/SpillDuration,Frame=(CheckFrame-1)%SpillDuration;
    if(Trial>=SpillCount)return;
    Aim=(WorldPoint(Duel.a.p)+WorldPoint(Duel.b.p))*.5+FVector(6,0,76);
    Eye=Aim+FVector(104,453,89);
    Lens=43;
    if(Duel.a.trauma.descending()){
        auto H=Hero.Sword->GetComponentLocation(),T=H+Hero.Sword->GetUpVector()*114;
        auto R=Rival.Skin->GetSocketLocation("foot_r"),L=Rival.Skin->GetSocketLocation("foot_l");
        UE_LOG(LogTemp,Display,TEXT("SPILL_POSE n=%d f=%d handle=%s tip=%s right=%s left=%s"),
            Trial,Frame,*H.ToString(),*T.ToString(),*R.ToString(),*L.ToString());
    }
    if(Trial>=15&&Frame==27){
        auto* Block=Rival.Shield;
        UE_LOG(LogTemp,Display,TEXT("SPILL_DEFENCE n=%d guard=%d pos=%s normal=%s"),
            Trial,int(Duel.b.block),*Block->GetComponentLocation().ToString(),*Block->GetUpVector().ToString());
    }
    if(Frame==39||Frame==58||Frame==108||Duel.cues.contacts)
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/
            FString::Printf(TEXT("Spill%d_%03d.png"),Trial,Frame),false,false);
}
