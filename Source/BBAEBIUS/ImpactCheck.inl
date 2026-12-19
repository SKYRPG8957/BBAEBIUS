// Native development fixture. Playback runs the real Game::tick/strike,
// hit sockets, skinned rigs, item release, renderer, and drop emitter.
// This file schedules attacks and observations only. It never sets damage.
bool ImpactCheck=FParse::Param(FCommandLine::Get(),TEXT("ArenaImpactCheck"));
bool ImpactFilm=FParse::Param(FCommandLine::Get(),TEXT("ArenaImpactFilm"));
// -ArenaNerveCheck changes only the development rehearsal. The opening
// is staged (stagger, previous wounds, spacing). The strike, loss of
// composure, duration, exit and damage all come from the live simulation.
bool NerveCheck=FParse::Param(FCommandLine::Get(),TEXT("ArenaNerveCheck"));
int ImpactFrames=NerveCheck?360:198;
struct FNerveSample {
    float Far=0,Lowest=500,Turn=1;
    unsigned Seen=0;
    int Gold=0,Attacks=0,Low=0,Hits=0;
    bool Illegal=false;
} Behavior;
void NerveSetup(int Test,int Frame){
    using namespace Sand;
    auto& G=Duel;
    if(!Frame){
        G.field=G.playerView=G.extendedStory=true;G.requestEntry=false;
        G.series=Series::Story;G.level=Test==2?4:Test==4?18:1;
        G.climate.forced=Climate::Clear;
        G.round();G.yaw=0;G.climate.thunder=90;
        G.a.p={-.88f,0,0};G.b.p={.88f,0,0};
        G.a.face={1,0,0};G.b.face={-1,0,0};
        if(Test<2)G.b.stun=.62f;
        if(Test==1)G.b.hp=G.b.maxHp*.30f;
        if(Test==2){G.a.hp=G.a.maxHp=500;G.a.armor=.52f;}
        else G.think=1.36f;
        if(Test==3)G.b.block=true;
        Behavior={};Behavior.Gold=G.purse.gold;
        if(ImpactFilm&&!Test)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("ImpactFilm")),true);
    }
    if((Test<2||Test==3)&&Frame==18){
        G.a.target=Chest;G.a.start(Slash,Test==1?.67f:.99f,false);
    }
    if(Test==4&&G.nerve.move==DuelNerve::Move::Bait&&G.nerve.age>.22f)G.a.cool=.55f;
}
void NerveView(int Test,int Frame,FVector& Eye,FVector& Aim,float& Lens,FPostProcessSettings& Post){
    using namespace Sand;
    using N=Sand::DuelNerve::Move;
    auto& G=Duel;
    auto& R=Behavior;
    const auto MoveNow=G.nerve.move;
    const auto& F=G.b;
    const float Distance=G.distance();
    const FVector Lead=WorldPoint(G.a.p),Other=WorldPoint(F.p);
    const float Height=float(Rival.Skin->GetSocketLocation("pelvis").Z-Other.Z);
    const float Sink=G.nerve.sink();
    R.Far=FMath::Max(R.Far,Distance);
    R.Seen|=1u<<int(MoveNow);
    R.Attacks=int(F.swingSerial);
    if(G.contacts)++R.Hits;
    if(MoveNow==N::Flee)R.Turn=FMath::Min(R.Turn,dot(F.face,(G.a.p-F.p).unit()));
    if(MoveNow==N::Fold){
        if(Sink>.95f){++R.Low;R.Lowest=FMath::Min(R.Lowest,Height);}
        if(F.swing||F.block||F.parry||F.hp<=0||G.phase!=Fight||G.purse.gold!=R.Gold)R.Illegal=true;
    }
    const float Wider=FMath::Clamp((Distance-1.75f)/4.5f,0.f,1.f);
    const float FocusRival=Test==1?.52f+.36f*Sink:Test==0?.54f+.16f*Wider:.5f;
    Aim=FMath::Lerp(Lead,Other,double(FocusRival))+FVector(0,0,98.-27.*Sink);
    Eye=Aim+FVector(-110.-47.*Wider,Test==1?-397.+57.*Sink:397.+308.*Wider,34.+60.*Wider-4.*Sink);
    Lens=58-7*Sink;
    Post.DepthOfFieldFstop=8;
    Post.DepthOfFieldFocalDistance=(Aim-Eye).Length();
    if(ImpactFilm&&Test<3&&Frame%2==0){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("ImpactFilm/%04d.png"),(CheckFrame-1)/2),false,false);
    }else if(!ImpactFilm&&(Frame==16||Frame==34||Frame==50||Frame==70||Frame==90||Frame==117||
             Frame==143||Frame==168||Frame==215||Frame==278||Frame==318||Frame==348)){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Nerve%d_%03d.png"),Test,Frame),false,false);
    }
    if(Frame%15==0||G.contacts){
        UE_LOG(LogTemp,Display,TEXT("NERVE_FRAME case=%d frame=%d move=%d hp=%.2f separation=%.2f hip=%.2f sink=%.3f contacts=%u"),
            Test,Frame,int(MoveNow),F.hp,Distance,Height,Sink,unsigned(G.contacts));
    }
    if(Frame!=ImpactFrames-1)return;
    const auto Was=[&](N M){return bool(R.Seen&(1u<<int(M)));};
    const bool Pass=Test==0?R.Hits>0&&Was(N::Flee)&&R.Turn<-.75f&&R.Far>4.3f&&Distance<R.Far-.35f:
        Test==1?R.Hits>0&&Was(N::Fold)&&R.Low>120&&R.Lowest>0&&R.Lowest<52&&!R.Illegal&&MoveNow!=N::Fold:
        Test==2?Was(N::Press)&&R.Attacks>=2&&R.Hits>0:
        Test==3?Was(N::GiveGround)&&F.hp==F.maxHp&&R.Far>2.35f:
        Was(N::Bait)&&Was(N::Riposte)&&R.Hits>0;
    if(!Pass)++ImpactFaults;
    UE_LOG(LogTemp,Display,TEXT("NERVE_CASE case=%d passed=%d seen=%u hits=%d attacks=%d far=%.2f turn=%.2f low=%d hip=%.2f illegal=%d"),
        Test,int(Pass),R.Seen,R.Hits,R.Attacks,R.Far,R.Turn,R.Low,R.Lowest,int(R.Illegal));
    if(Test==4){
        UE_LOG(LogTemp,Display,TEXT("ARENA_NERVE_END failures=%d"),ImpactFaults);
        FPlatformMisc::RequestExit(false);
    }
}
struct FImpactMetrics {
    int Hits=0,Peak=0,Stains=0,Parts=0;
    float Low=0,Depth=0,Smallest=1,Pitch=0;
} Sample;
int ImpactFaults=0;
int ImpactKeys(){
    using namespace Sand;
    Title=false;Entrance=Intro=0;
    const int Frame=CheckFrame++%ImpactFrames;
    const int Test=(CheckFrame-1)/ImpactFrames;
    if(NerveCheck){NerveSetup(Test,Frame);return 0;}
    auto& G=Duel;
    if(Frame==0){
        G.level=Test==2?2:1;
        G.climate.forced=Climate::Clear;
        G.round();G.yaw=Tau*.25f;G.think=95;G.climate.thunder=90;
        G.a.p={0,-.83f,0};G.b.p={0,.83f,0};
        G.a.face={0,1,0};G.b.face={0,-1,0};G.b.root=95;G.b.skill=.93f;
        Sample={};
        if(ImpactFilm&&Test==0)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("ImpactFilm")),true);
    }
    if(Frame==11||(Test==0&&Frame==88)){
        G.b.target=Test==0?Arm:Chest;
        G.b.start(Test==2?Smash:Slash,1.f,true);
    }
    if(Test==3&&Frame>6&&Frame<76)return Guard;
    return Test==0&&Frame>145&&Frame<164?Guard:0;
}
void ImpactView(FVector& Eye,FVector& Aim,float& Lens,FPostProcessSettings& Post){
    using namespace Sand;
    const int Frame=(CheckFrame-1)%ImpactFrames,Test=(CheckFrame-1)/ImpactFrames;
    if(NerveCheck){NerveView(Test,Frame,Eye,Aim,Lens,Post);return;}
    auto& G=Duel;
    const auto& F=G.a;
    const auto Point=Hero.ImpactLocation(Test==0?Arm:Chest,F);
    const auto Spine=Hero.Skin->GetSocketTransform("spine_01");
    const auto Root=WorldPoint(F.p);
    int Live=0,Stains=0;
    for(auto& D:G.dust)if(D.type==1&&D.life>0)++Live;
    for(auto& D:Drops.marks)if(D.life>0&&D.age>=0)++Stains;
    if(G.contacts&1){
        ++Sample.Hits;
        Sample.Depth=FMath::Max(Sample.Depth,G.lastContact.depth);
        UE_LOG(LogTemp,Display,TEXT("IMPACT_CONTACT case=%d frame=%d zone=%d move=%d kind=%d depth=%.3f drops=%d source=%s"),
            Test,Frame,G.lastContact.zone,G.b.move,int(F.trauma.kind),G.lastContact.depth,G.lastContact.drops,*Point.ToCompactString());
    }
    Sample.Peak=FMath::Max(Sample.Peak,Live);
    Sample.Parts=FMath::Max(Sample.Parts,Hero.Pieces);
    Sample.Stains=FMath::Max(Sample.Stains,Stains);
    Sample.Low=FMath::Max(Sample.Low,F.trauma.low);
    Sample.Smallest=FMath::Min(Sample.Smallest,float(Spine.GetScale3D().GetMin()));
    Sample.Pitch=FMath::Max(Sample.Pitch,float(FMath::Abs(Spine.Rotator().Pitch)));
    const float Close=StoryEntrance::pulse(float(Frame),Test==0?76.f:10.f,Test==0?117.f:41.f,154.f,194.f);
    Aim=FMath::Lerp(Root+FVector(0,52,114),Test==0?Spine.GetLocation()+FVector(22,4,26):
        Spine.GetLocation()+FVector(0,10,10),double(Close));
    Eye=Aim+FVector(287-138*Close,108+19*Close,28-12*Close);
    Lens=57-18*Close;
    Post.DepthOfFieldFstop=9;
    Post.DepthOfFieldFocalDistance=(Aim-Eye).Length();
    const bool Still=Frame==35||Frame==52||Frame==65||Frame==91||Frame==127||Frame==133||Frame==164||Frame==185;
    if(ImpactFilm&&Test<3&&Frame%2==0){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("ImpactFilm/%04d.png"),(CheckFrame-1)/2),false,false);
    }else if(!ImpactFilm&&Still){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Impact%d_%03d.png"),Test,Frame),false,false);
    }
    if(Frame!=ImpactFrames-1)return;
    const bool ok=Test==0?Sample.Hits==2&&F.severed&&Sample.Parts==1&&G.debris[3].active&&
         Sample.Peak>=25&&Sample.Stains>0&&F.bleed>0&&F.warmth<100&&!F.canBlock():
        Test==1?Sample.Hits==1&&F.trauma.kind==InjuryKind::Cut&&Sample.Peak>0&&F.bleed>0&&!F.severed:
        Test==2?Sample.Hits==1&&F.trauma.kind==InjuryKind::Internal&&Sample.Depth>.8f&&Sample.Peak==0&&F.bleed==0:
        Sample.Hits==1&&Sample.Depth==0&&Sample.Peak==0&&F.hp==F.maxHp&&F.bleed==0;
    if(!ok)++ImpactFaults;
    UE_LOG(LogTemp,Display,TEXT("IMPACT_CASE case=%d gameplay=%d hits=%d parts=%d hp=%.2f bleed=%.2f warmth=%.2f peak=%d stains=%d maxFall=%.3f minSpineScale=%.3f maxPitch=%.2f guard=%d"),
        Test,int(ok),Sample.Hits,Sample.Parts,F.hp,F.bleed,F.warmth,Sample.Peak,Sample.Stains,Sample.Low,Sample.Smallest,Sample.Pitch,int(F.canBlock()));
    if(Test==3){
        UE_LOG(LogTemp,Display,TEXT("ARENA_IMPACT_END gameplay_failures=%d"),ImpactFaults);
        FPlatformMisc::RequestExit(false);
    }
}
