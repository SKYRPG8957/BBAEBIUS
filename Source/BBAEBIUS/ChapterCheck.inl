// Included inside the development-only runtime. -ArenaChapterTest uses the
// ordinary player camera, HUD and 60 Hz Verify path. This is a set of staged
// encounters, not evidence that the entire campaign was beaten in sequence.
bool Chapters=FParse::Param(FCommandLine::Get(),TEXT("ArenaChapterTest"));
struct FChapterSweep {
    struct FCase {
        const TCHAR* Label;
        int Level,Rank;
        Sand::School Kit;
    };
    static constexpr int Count=14;
    const FCase& Current()const{
        using K=Sand::School;
        static const FCase Cases[]={
            {TEXT("Story_01_1-1_Murmillo"),1,1,K::Murmillo},
            {TEXT("Story_02_1-2_Thraex"),2,1,K::Thraex},
            {TEXT("Story_03_2-1_Hoplomachus"),3,2,K::Hoplomachus},
            {TEXT("Story_04_2-2_Secutor"),4,2,K::Secutor},
            {TEXT("Story_05_3-1_Retiarius"),5,3,K::Retiarius},
            {TEXT("Story_06_3-2_Murmillo"),6,3,K::Murmillo},
            {TEXT("Story_07_4-1_MountedTeams"),7,3,K::Retiarius},
            {TEXT("Story_08_4-2_Bridge"),8,4,K::Retiarius},
            {TEXT("Story_09_5-1_Hoplomachus"),9,5,K::Hoplomachus},
            {TEXT("Story_10_5-2_Secutor"),10,5,K::Secutor},
            {TEXT("Infinite_10_Retiarius"),10,5,K::Retiarius},
            {TEXT("Infinite_11_Slinger"),11,5,K::Slinger},
            {TEXT("Infinite_20"),20,5,Sand::fixture(Sand::Series::Infinite,20).school},
            {TEXT("Infinite_53_Slinger"),53,5,K::Slinger}
        };
        static_assert(sizeof(Cases)/sizeof(*Cases)==Count);
        return Cases[Index];
    }
    int Index=0,Age=0,CombatFrame=0,ResultFrame=0,Failures=0,Shots=0,Files=0;
    int WriteWait=0,PreviousHits=0;
    bool Next=true,Windup=false,Done=false,Carry=false;
    FString Pending;
    FDateTime Prior;
    bool StoryBout()const{return Index<10;}
    int Outcome()const{
        return Index==0?Sand::Reward:Index==9?Sand::Champion:Index==12?Sand::Defeat:Sand::Fight;
    }
    void Require(bool Passed,const TCHAR* Label){
        if(!Passed)++Failures;
        UE_LOG(LogTemp,Display,TEXT("CHAPTER_CHECK case=%s age=%d check=%s pass=%d"),
            Current().Label,Age,Label,int(Passed));
    }
    void Capture(const TCHAR* Label,int Frame){
        if(!Pending.IsEmpty()){Require(false,TEXT("capture_overlap"));return;}
        const FString Folder=FPaths::ProjectSavedDir()/TEXT("Chapters");
        IFileManager::Get().MakeDirectory(*Folder,true);
        Pending=Folder/FString::Printf(TEXT("%s.png"),Label);
        Prior=IFileManager::Get().GetTimeStamp(*Pending);
        WriteWait=0;
        FScreenshotRequest::RequestScreenshot(Pending,false,false);
        ++Shots;
        UE_LOG(LogTemp,Display,TEXT("CHAPTER_SHOT name=%s frame=%d age=%d file=%s"),Label,Frame,Age,*Pending);
    }
    void Poll(){
        if(Pending.IsEmpty())return;
        auto& IO=IFileManager::Get();
        const auto Size=IO.FileSize(*Pending);
        if(Size>1024&&IO.GetTimeStamp(*Pending)!=Prior){
            ++Files;
            UE_LOG(LogTemp,Display,TEXT("CHAPTER_SAVED file=%s bytes=%lld"),*Pending,(long long)Size);
        }else if(++WriteWait<120)return;
        else Require(false,TEXT("fresh_png_timeout"));
        Pending.Empty();
    }
} ChaptersRun;

// Setup is intentionally separate from observations. Only the starting card,
// clear weather, approach distance and final exchange fixtures are staged.
// No assignment to phase, winner, missile, upgrades or rendered actor slots.
int ChapterKeys(){
    using namespace Sand;
    auto& C=ChaptersRun;
    auto& G=Duel;
    if(C.Done)return 0;
    ++CheckFrame;
    if(C.Next){
        if(C.Age>0){
            if(!C.Pending.IsEmpty()||C.Index+1>=C.Count)return 0;
            ++C.Index;
        }
        C.Age=C.CombatFrame=C.ResultFrame=0;
        C.Next=C.Windup=false;
        Title=false;Entrance=Intro=0;
        Director.Fresh=true;
        G.field=G.playerView=true;
        G.requestEntry=false;G.climate.forced=Climate::Clear;
        const auto& Spec=C.Current();
        const auto SeriesId=C.StoryBout()?Series::Story:Series::Infinite;
        if(!C.Carry){
            if(G.series!=SeriesId)G.selectSeries(SeriesId);
            G.level=Spec.Level;G.round();
        }
        const float Gap=C.Index==6?58.f:Spec.Kit==School::Slinger?10.f:
            C.Index==7?8.f:C.Index==12?4.6f:C.Index==0?3.35f:4.35f;
        G.a.p.x=-Gap*.5f;G.b.p.x=Gap*.5f;
        if(C.Outcome()==Reward||C.Outcome()==Champion)G.think=3.f;
        C.PreviousHits=G.hits;
        UE_LOG(LogTemp,Display,TEXT("CHAPTER_SETUP case=%s level=%d source=%s gap_m=%.2f think=%.2f clear=1 camera=player"),
            Spec.Label,Spec.Level,C.Carry?TEXT("reward_input"):TEXT("fixture"),Gap,G.think);
        C.Carry=false;
    }
    ++C.Age;
    if(C.ResultFrame){
        // The same key bits consumed by Game::update for selection, continue and retry.
        return C.Outcome()==Reward?(One|ContinueRun):C.Outcome()==Champion?ContinueRun:Restart;
    }
    if(C.CombatFrame){
        const int T=C.Age-C.CombatFrame;
        if(T==1){
            const bool Lose=C.Outcome()==Defeat;
            (Lose?G.a:G.b).hp=1.f;
            UE_LOG(LogTemp,Display,TEXT("CHAPTER_SETUP case=%s final_exchange=1 low_hp=%s hp=1 action=%s"),
                C.Current().Label,Lose?TEXT("hero"):TEXT("opponent"),Lose?TEXT("await_ai"):TEXT("heavy"));
        }
        if(C.Outcome()!=Defeat&&T<=9)return Heavy|(T==1?Focus:0);
        // A blocked opening is a valid defence. Keep using ordinary inputs
        // until an exchange finishes instead of waiting forever on a miss.
        if(G.phase!=Fight||C.Outcome()==Defeat)return 0;
        int Keys=G.distance()>1.47f?Sand::Forward:0;
        if(T%12==3)Keys|=Focus;
        if(G.distance()<1.82f&&G.a.freeToAct()&&!G.a.cool&&G.a.charging<.34f)Keys|=Light;
        return Keys;
    }
    if(C.Index==6)return Sand::Forward;
    if(C.Current().Kit==School::Slinger||C.Index==12)return 0;
    if(C.Age<=18)return Sand::Forward|Creep;
    return C.Outcome()==Fight?Guard:0;
}

// Called after the render actors, missile geometry and normal camera have been
// updated. Capture the HUD only once the game's own result delay has elapsed.
void ChapterObserve(const FPerformer& Opponent){
    using namespace Sand;
    auto& C=ChaptersRun;
    if(C.Done)return;
    const auto& G=Duel;
    C.Poll();
    auto Finish=[&](){
        C.Require(C.Shots==17&&C.Files==17,TEXT("fresh_screenshots"));
        C.Done=true;
        UE_LOG(LogTemp,Display,TEXT("ARENA_CHAPTERS_END failures=%d shots=%d frames=%d files=%d"),
            C.Failures,C.Shots,CheckFrame,C.Files);
        FPlatformMisc::RequestExitWithStatus(false,C.Failures?1:0);
    };
    if(CheckFrame>3000){C.Require(false,TEXT("run_timeout"));Finish();return;}
    if(C.Next){
        if(C.Index+1==C.Count&&C.Pending.IsEmpty())Finish();
        return;
    }
    // The mounted defeat must survive three horse contacts, a fall, the
    // next strike on foot, and the normal result delay. All milestones
    // below remain mandatory, including freshly rendered result frames.
    const int Budget=C.Outcome()==Defeat?780:C.Outcome()==Fight?240:540;
    if(C.Age>Budget){
        UE_LOG(LogTemp,Display,TEXT("CHAPTER_TIMEOUT phase=%d hp=%.1f/%.1f hits=%d horse=%d gap=%.2f"),
            G.phase,G.a.hp,G.b.hp,G.hits,G.mount.hits,G.distance());
        C.Require(false,TEXT("encounter_timeout"));
        C.Next=true;return;
    }
    const auto& Spec=C.Current();
    if(C.ResultFrame){
        if(C.Outcome()==Reward){
            C.Carry=G.phase==Fight&&G.level==2&&G.upgrades[0]==1&&G.series==Series::Story;
            C.Require(C.Carry,TEXT("sword_and_next_bout"));
        }else if(C.Outcome()==Champion){
            C.Require(G.phase==Reward&&G.endless&&G.series==Series::Infinite,TEXT("enter_infinite"));
        }else C.Require(G.phase==Fight&&G.level==1&&G.a.hp==G.a.maxHp,TEXT("restart_after_defeat"));
        C.Next=true;return;
    }
    if(C.CombatFrame){
        if(G.phase==Fight||G.wait<=(G.phase==Reward?1.46f:.96f)||!C.Pending.IsEmpty())return;
        const bool Lose=C.Outcome()==Defeat;
        if(Lose)C.Require(G.mount.hits==3&&G.mount.fled&&!G.a.mounted,TEXT("horse_then_rider"));
        C.Require(G.phase==C.Outcome()&&(Lose?G.a.hp<=0&&G.b.hp>0&&G.hurtHero>0:
            G.b.hp<=0&&G.a.hp>0&&G.hits>C.PreviousHits&&G.hurtRival>0),TEXT("combat_result"));
        UE_LOG(LogTemp,Display,TEXT("CHAPTER_RESULT case=%s phase=%d wait=%.3f hero=%.1f foe=%.1f hits=%d"),
            Spec.Label,G.phase,G.wait,G.a.hp,G.b.hp,G.hits);
        if(G.phase==C.Outcome()){
            C.ResultFrame=C.Age;
            C.Capture(Lose?TEXT("Result_Defeat"):G.phase==Champion?TEXT("Result_Champion"):TEXT("Result_Reward"),CheckFrame);
        }else C.Next=true;
        return;
    }
    const bool Sling=Spec.Kit==School::Slinger;
    C.Windup|=G.b.throwing==Throw::Stone;
    if(Sling){
        if(G.missile.type!=Throw::Stone||G.missile.time<.32f*G.missile.flight)return;
        C.Require(C.Windup&&Flight.size>0,TEXT("ai_stone_in_flight"));
    }else if(C.Age<(C.Index==6?52:C.Index==0?38:28))return;
    const bool Mounted=C.Index==6||C.Index==12||C.Index==13;
    const bool Match=C.StoryBout()?G.series==Series::Story&&G.card.stage==C.Index/2+1&&G.card.bout==C.Index%2+1:
        G.series==Series::Infinite&&G.endless&&G.card.prestige==Spec.Level-10;
    C.Require(Match&&G.level==Spec.Level&&G.b.school==Spec.Kit&&G.b.rank==Spec.Rank&&
        G.phase==Fight&&G.a.hp>0&&G.b.hp>0,TEXT("encounter"));
    C.Require(!Title&&!Paused&&!Director.First&&G.field&&G.playerView&&Hero.Skin&&Hero.Skin->IsRegistered()&&
        Hero.Skin->IsVisible()&&Opponent.Skin&&Opponent.Skin->IsRegistered()&&Opponent.Skin->IsVisible()&&
        Opponent.Kit==Spec.Kit&&!Opponent.Skin->GetOwner()->IsHidden(),TEXT("player_and_rival"));
    C.Require(G.a.mounted==Mounted&&bool(Steed.Horse&&Steed.Horse->IsVisible())==Mounted,TEXT("horse"));
    C.Require(bool(Bridge.Owner)==(C.Index==7)&&(C.Index!=7||(G.a.p.z==DeckZ&&G.b.p.z==DeckZ)),TEXT("venue"));
    C.Require(Team.Visible==(C.Index==6),TEXT("squad_visibility"));
    if(C.Index==6){
        bool Five=G.standing(true)==5&&G.standing(false)==5;
        int Secutors=0,Murmillos=0;
        for(const auto& Lane:G.lanes){
            Five&=Lane.ally.rank==2&&Lane.rival.rank==3;
            Secutors+=Lane.rival.school==School::Secutor;
            Murmillos+=Lane.rival.school==School::Murmillo;
        }
        for(const auto& Actor:Team.Member)Five&=Actor.Skin&&Actor.Skin->IsRegistered();
        C.Require(Five&&Secutors==2&&Murmillos==2,TEXT("five_on_five"));
    }
    UE_LOG(LogTemp,Display,TEXT("CHAPTER_OBSERVED case=%s level=%d rank=%d school=%d mounted=%d gap_m=%.2f stone=%d"),
        Spec.Label,G.level,G.b.rank,int(G.b.school),int(G.a.mounted),G.distance(),int(G.missile.type==Throw::Stone));
    C.Capture(Spec.Label,CheckFrame);
    C.CombatFrame=C.Age;
    C.Next=C.Outcome()==Fight;
}
