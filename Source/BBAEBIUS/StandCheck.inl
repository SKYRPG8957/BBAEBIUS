// Included in FArenaRuntime before Verify in Development only. Drive the
// existing 60 Hz verification clock. Never author crowd counters or damage.
#if defined(BBAEBIUS_STAND_CHECK_NATIVE)
bool StandCheck=true,StandFilm=false,StandEncore=false;
#else
bool StandEncore=FParse::Param(FCommandLine::Get(),TEXT("ArenaStandEncore"));
bool StandCheck=StandEncore||FParse::Param(FCommandLine::Get(),TEXT("ArenaStandCheck"));
bool StandFilm=FParse::Param(FCommandLine::Get(),TEXT("ArenaStandFilm"));
#endif
static constexpr int StandNear=91,StandCentre=1261,StandBout=2131,StandLast=2463;
// Victory is earned on 2415. Keep the original 525-frame verification
// intact. The extended film ends just before the 2.65 s room transition.
int StandEnd()const{return StandEncore?2574:StandLast;}
int StandFaults=0,StandPictures=0,StandSamples=0;
unsigned StandCursor=0;
struct FStandMetrics {
    int Jeers=0,Kings=0,Throws=0,Landings=0,Counters=0,Streaks=0,Wins=0;
    int PeakFlowers=0,Stopped=0,Gold=0,WinFrame=0;
    bool OverWall=false,Turned=false,Settled=false,NearText=false,FarText=false;
    Sand::V Land{},Rest{};
    float LandAngle=0;
} StandStats;
static Sand::V StandOut(){return Sand::dir(.72f);}
bool StandWindow(int N)const{
    // Even, half-open intervals. Each pair of simulation frames produces one
    // image and 1,600 stereo samples at 48 kHz. Skip long, uneventful holds.
    return (N>=24&&N<72)||(N>=120&&N<180)||(N>=484&&N<568)||
        (N>=686&&N<910)||(N>=920&&N<1088)||(N>=1184&&N<1230)||
        (N>=1540&&N<1588)||(N>=2084&&N<2126)||(N>=2132&&N<(StandEncore?2574:2462));
}
bool StandStill(int N)const{
    if(StandEncore)for(int Shot:{2464,2480,2496,2512,2532,2556,2566,2572})
        if(N==Shot)return true;
    for(int Shot:{48,138,500,538,700,721,737,752,774,791,794,803,837,889,
                  922,954,1010,1210,1290,1708,1960,2118,2136,2184,
                  2204,2220,2280,2347,2370,2416,2430,2448})
        if(N==Shot)return true;
    return false;
}
void StandRequire(bool Passed,const char* Name){
    if(Passed)return;
    ++StandFaults;
#if defined(BBAEBIUS_STAND_CHECK_NATIVE)
    std::fprintf(stderr,"Stand failure frame %d %s\n",CheckFrame,Name);
#else
    UE_LOG(LogTemp,Error,TEXT("STAND_FAIL frame=%d reason=%s"),CheckFrame,UTF8_TO_TCHAR(Name));
#endif
}
int StandKeys(){
    using namespace Sand;
    Title=false;Entrance=Intro=0;FrameStep=1.f/60;
    const int N=++CheckFrame;
    auto& G=Duel;
    if(N==1||N==StandNear||N==StandCentre||N==StandBout){
        G.series=Series::Classic;G.field=G.playerView=true;G.extendedStory=false;
        G.climate.forced=Climate::Clear;G.requestEntry=N==1;
        G.restart();G.scriptedOpponent=true;G.orbit=0;G.climate.next=180;G.climate.thunder=180;
        G.prev=0;G.b.block=false;G.a.mounted=G.b.mounted=false;
        Director.Fresh=true;
        if(N!=1){
            const V Out=StandOut();
            G.a.p=N==StandCentre?V{-.76f,0,0}:Out*114;
            G.a.face=N==StandCentre?V{1,0,0}:Out.right();
            G.b.p=G.a.p+G.a.face*1.52f;G.b.face=G.a.face*(-1);
            G.yaw=atan2f(G.a.face.y,G.a.face.x);
        }
        // Four actual attack inputs against a lightly equipped opponent.
        // No direct receive, applause, parry or award injection.
        if(N==StandBout){G.b.hp=G.b.maxHp=42;G.b.armor=0;}
#if !defined(BBAEBIUS_STAND_CHECK_NATIVE)
        if(N==1){
            const FString Directory=FPaths::ProjectSavedDir()/(StandEncore?
                (StandFilm?TEXT("StandEncoreFilm"):TEXT("StandEncore")):
                (StandFilm?TEXT("StandFilm"):TEXT("StandCheck")));
            StandRequire(IFileManager::Get().DirectoryExists(*Directory)||
                IFileManager::Get().MakeDirectory(*Directory,true),"capture directory");
            if(StandFilm)ProofAudio.Reset();
        }
#endif
    }
    const int Attack=N-StandBout;
    if(Attack==18)G.b.start(Slash,.35f,true);
    if(Attack>=48&&Attack<57)return Guard;
    if(Attack>=72&&Attack<79)return Light;
    if(Attack>=125&&Attack<136)return Heavy;
    if(Attack>=186&&Attack<201)return Light;
    if(Attack>=254&&Attack<273)return Heavy;
    return 0;
}
void StandObserve(bool KingVisible,int Rendered){
    using R=Sand::Spectacle::Reaction;
    auto& Stats=StandStats;
    const int N=CheckFrame;
    const bool Near=N>=StandNear&&N<StandCentre;
    const bool Centre=N>=StandCentre&&N<StandBout;
    const auto& G=Duel;
    const auto& Crowd=Spectators;
    Sand::Spectacle::Event E;
    while(Crowd.next(StandCursor,E)){
        StandRequire(E.bout==G.boutId,"stale bout");
        if(E.kind==R::Jeer){
            ++Stats.Jeers;
            StandRequire((Near||Centre)&&std::abs(E.at-7)<.05f,"jeer time");
        }else if(E.kind==R::King){
            ++Stats.Kings;
            StandRequire((Near||Centre)&&E.line&&*E.line&&std::abs(E.at-14)<.05f,"king time or subtitle");
        }else if(E.kind==R::Stone){
            ++Stats.Throws;
            StandRequire(Near&&E.point.z>4.4f&&std::abs(E.at-10.5f)<.05f,"seat launch");
        }else if(E.kind==R::Landing){
            ++Stats.Landings;Stats.Land=E.point;
            Stats.LandAngle=Crowd.stones.shots[0].rock.angle;
            StandRequire(Near&&std::abs(E.point.z)<.12f&&E.strength>0,"first landing");
        }else if(E.kind==R::Counter)++Stats.Counters;
        else if(E.kind==R::Streak)++Stats.Streaks;
        else if(E.kind==R::Victory){
            ++Stats.Wins;Stats.Gold=G.purse.gold;Stats.WinFrame=N;
        }
        else StandRequire(false,"unexpected event");
#if !defined(BBAEBIUS_STAND_CHECK_NATIVE)
        UE_LOG(LogTemp,Display,TEXT("STAND_EVENT frame=%d serial=%u bout=%u kind=%d at=%.3f point=%.3f,%.3f,%.3f zone=%d side=%d"),
            N,E.serial,E.bout,int(E.kind),E.at,E.point.x,E.point.y,E.point.z,E.zone,E.side);
#endif
    }
    if(N<StandNear)StandRequire(G.entry.holding()&&!KingVisible&&!Crowd.activeStones&&!Crowd.boo,"gate");
    if(Near||Centre)StandRequire(G.a.hp==G.a.maxHp&&!G.a.stun&&!G.hurtHero,"crowd caused damage");
    if(!Near)StandRequire(!Rendered&&!Crowd.activeStones,"offstage or central throw");
    if(N==700||N==720){
        const auto& Cast=Crowd.stones.act;
        StandRequire(Cast.slot>=0&&Cast.held==(N==700)&&Cast.shot.seat>=0,"throw reservation");
#if !defined(BBAEBIUS_STAND_CHECK_NATIVE)
        StandRequire(Rendered==1&&FrontRow.ThrowSeat==Cast.shot.seat&&
            FrontRow.PalmErrorCm>=0&&FrontRow.PalmErrorCm<2,"right palm contact");
        UE_LOG(LogTemp,Display,TEXT("STAND_HAND frame=%d seat=%d render=%d held=%d error_cm=%.3f"),
            N,FrontRow.ThrowSeat,Rendered,int(Cast.held),FrontRow.PalmErrorCm);
#endif
    }
    if(Near&&Crowd.activeStones){
        StandRequire(Rendered==1&&Crowd.activeStones==1,"stone component missing");
        const auto& S=Crowd.stones.shots[0];
        const auto& Rock=S.rock;
        const float Radius=std::hypot(Rock.p.x,Rock.p.y);
        if(std::abs(Radius-Sand::Game::FieldRadius)<.17f){
            StandRequire(Rock.p.z-Rock.radius>Sand::StandStones::WallHeight,"wall clipping");
            Stats.OverWall=true;
        }
        if(S.landed&&Rock.angle-Stats.LandAngle>8&&(Rock.p-Stats.Land).len()>.4f)Stats.Turned=true;
        if(S.landed&&!Rock.awake){
            if(!Stats.Stopped)Stats.Rest=Rock.p;
            ++Stats.Stopped;
            StandRequire((Stats.Rest-Rock.p).len()<.001f&&Rock.grounded&&
                Rock.spin.len()<.001f&&Rock.v.len()<.001f,"sleep drift");
            Stats.Settled=Stats.Stopped>=15;
        }
    }
    if((Near&&N<929)||(Centre&&N<2099)||N>=StandBout+2)StandRequire(!KingVisible,"unexpected subtitle");
    if(Near&&N>=930&&KingVisible)Stats.NearText=true;
    if(Centre&&N>=2100&&KingVisible)Stats.FarText=true;
    if(N==1220||N==StandCentre+1||N==StandBout+2)StandRequire(!KingVisible,"subtitle did not expire or reset");
    if(N==StandCentre-1)StandRequire(Stats.OverWall&&Stats.Turned&&Stats.Settled&&Stats.NearText,"near presentation");
    if(N==StandBout-1)StandRequire(Stats.FarText&&Stats.Throws==1&&Stats.Landings==1,"centre presentation");
    if(N==StandBout+1)StandRequire(!Crowd.activeFlowers&&!Crowd.thrown&&!Crowd.boo,"restart residue");
    if(N>=StandBout&&Crowd.activeFlowers>Stats.PeakFlowers)Stats.PeakFlowers=Crowd.activeFlowers;
    if(N==2448){
        StandRequire(Stats.Wins==1&&G.phase==Sand::Reward&&G.wait<.85f&&Crowd.activeFlowers>0,
            "victory before room");
#if !defined(BBAEBIUS_STAND_CHECK_NATIVE)
        UE_LOG(LogTemp,Display,TEXT("STAND_BLOOM frame=%d active=%d launched=%d wait=%.3f"),
            N,Crowd.activeFlowers,Crowd.launched,G.wait);
#endif
    }
    if(N==StandBout+60)StandRequire(G.roundParries==1&&Crowd.thrown==23,"parry wave");
    if(N==StandBout+232)StandRequire(G.hits==3&&Stats.Counters==1&&Stats.Streaks==1&&Crowd.thrown==35,"combat flowers");

    if(StandEncore&&Stats.Wins){
        StandRequire(Stats.Wins==1&&Stats.WinFrame==2415&&G.phase==Sand::Reward&&
            G.purse.paidBout==G.boutId&&G.purse.boughtBout!=G.boutId&&
            G.purse.gold==Stats.Gold&&Stats.Gold==G.purse.earned,"duplicate award or early purchase");
        if(N==2556||N==2572){
            int Rest=0,Hoops=0;
            for(int Slot=0;Slot<Crowd.MaxFlowers;++Slot){
                const auto& Rose=Crowd.flowers.at(Slot);
                if(!Rose.active||!Rose.landed||Rose.age>G.wait+.002f||
                   (Rose.p-G.a.p).len()>4.5f)continue;
                ++Rest;
                if(Crowd.stems[Slot].wreath)++Hoops;
            }
            StandRequire(Rest>=6&&Hoops>=1&&Crowd.launched<=Crowd.thrown,"bouquets near winner");
#if !defined(BBAEBIUS_STAND_CHECK_NATIVE)
            UE_LOG(LogTemp,Display,TEXT("STAND_ENCORE frame=%d wait=%.3f landed=%d wreaths=%d gold=%d"),
                N,G.wait,Rest,Hoops,G.purse.gold);
#endif
        }
    }
    const bool Save=StandFilm?(StandWindow(N)&&N%2==0):StandStill(N);
    if(Save){
#if !defined(BBAEBIUS_STAND_CHECK_NATIVE)
        const FString File=StandFilm?
            FString::Printf(TEXT("%s/%04d.png"),StandEncore?TEXT("StandEncoreFilm"):TEXT("StandFilm"),StandPictures):
            FString::Printf(TEXT("%s/%04d.png"),StandEncore?TEXT("StandEncore"):TEXT("StandCheck"),N);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/File,false,false);
#endif
        ++StandPictures;
    }
    if(N<StandEnd()&&!(G.phase==Sand::Reward&&G.wait>(StandEncore?2.66f:.83f)))return;
    StandRequire(N==StandEnd(),"early award");
    if(StandEncore)StandRequire(std::abs(G.wait-2.65f)<.01f,"encore duration");
    StandRequire(Stats.Kings==2&&Stats.Jeers==2&&Stats.Landings==1&&Stats.Throws==1,"pressure counts");
    StandRequire(G.hits==4&&G.phase==Sand::Reward&&Stats.Wins==1&&Stats.PeakFlowers>0&&Crowd.thrown==111,"victory wave");
    StandRequire(StandPictures==(StandEncore?(StandFilm?581:40):(StandFilm?525:32)),"capture count");
    if(StandFilm)StandRequire(StandSamples==StandPictures*1600,"film samples");
#if !defined(BBAEBIUS_STAND_CHECK_NATIVE)
    UE_LOG(LogTemp,Display,TEXT("ARENA_STAND_END failures=%d png=%d samples=%d jeer=%d king=%d throw=%d landing=%d wall=%d roll=%d rest=%d hits=%d parry=%u counter=%d streak=%d win=%d peak=%d"),
        StandFaults,StandPictures,StandSamples,Stats.Jeers,Stats.Kings,Stats.Throws,Stats.Landings,
        int(Stats.OverWall),int(Stats.Turned),int(Stats.Settled),G.hits,G.roundParries,Stats.Counters,Stats.Streaks,Stats.Wins,Stats.PeakFlowers);
    FPlatformMisc::RequestExitWithStatus(false,StandFaults?5:0);
#endif
}
struct FStandShot {
    Sand::V eye{},aim{};
    float lens=0,stop=11;
};
FStandShot StandLens(int N)const{
    using namespace Sand;
    const auto Out=StandOut(),Side=Out.right();
    if(N>=484&&N<686){
        return {Out*116.6f-Side*2.3f+Up*3.80f,Out*122.3f+Side*.6f+Up*4.38f,46,7};
    }
    const auto& Stones=Spectators.stones;
    if(N>=686&&N<726&&Stones.act.slot>=0){
        const auto& Cast=Stones.act;
        const auto Front=RailAct::inward(Cast.shot.seat);
        const auto Base=RailAct::place(Cast.shot.seat);
        const float Pan=RailAct::smooth((Cast.age+.31f)/.41f);
        // On the throwing side of the shoulder, hold the face and the
        // cocked hand in shot. Lead the palm into open space at release.
        return {Base+Front*2.34f+Front.right()*1.99f+Up*1.56f,
            Base+Front*(.04f+.30f*Pan)+Front.right()*.13f+Up*1.41f,42,4.5f};
    }
    if(N>=726&&N<790&&Spectators.activeStones){
        const auto& Shot=Stones.shots[0];
        const auto Rock=Shot.rock.p;
        const auto Line=Shot.aim-Shot.hand;
        const V Along=V{Line.x,Line.y,0}.unit();
        const float Dip=RailAct::smooth((3.6f-Rock.z)/2.7f);
        // Follow the same side of the line over the parapet. Hold high
        // while passing the fighters; the old 780 cut crossed a torso.
        return {Rock+Along.right()*3.02f-Along*(.28f+1.51f*Dip)+Up*(1.16f+1.36f*Dip),
            Rock+Along*.32f-Up*.12f,45,6};
    }
    if(((N>=790&&N<910)||(N>=1184&&N<1244))&&Spectators.activeStones){
        const auto& Rock=Stones.shots[0].rock;
        const V Base{Rock.p.x,Rock.p.y,0};
        return {Base-Out*.73f-Side*1.9f+Up*.53f,
            Base+Up*cap(.09f+Rock.p.z*.74f,.11f,1.65f),43};
    }
    if(N>=StandBout+32){
        const auto Centre=mix(Duel.a.p,Duel.b.p,.5f);
        if(StandEncore&&N>=2400){
            // Follow the throw up, then follow the roses back to the sand.
            // Stay on the same side of the duel and keep the HUD above it.
            const float Open=RailAct::smooth((N-2400)/53.f);
            const float Follow=RailAct::smooth((N-2450)/86.f);
            const V Eye=Centre-Out*(4.1f+4.54f*Open-3.42f*Follow)-
                Side*(.52f+.34f*Open+1.52f*Follow)+Up*(1.22f+.92f*Open-.79f*Follow);
            const V Aim=Centre+Up*(1.35f+.89f*Open-1.22f*Follow)-Side*(.32f*Follow);
            return {Eye,Aim,48+13*Open-8*Follow,10};
        }
        const float Open=RailAct::smooth((N-2400)/57.f);
        return {Centre-Out*(4.1f+3.4f*Open)-Side*.52f+Up*(1.22f+.24f*Open),
            Centre+Up*(1.35f+1.48f*Open),48+9*Open};
    }
    return {}; // normal camera at the gate, approach, royal captions and centre
}
#if !defined(BBAEBIUS_STAND_CHECK_NATIVE)
void StandView(FVector& Eye,FVector& Aim,float& Lens,FPostProcessSettings& Post){
    const auto Cut=StandLens(CheckFrame);
    if(!Cut.lens)return;
    Eye=WorldPoint(Cut.eye);
    Aim=WorldPoint(Cut.aim);
    Lens=Cut.lens;
    Post.DepthOfFieldFstop=Cut.stop;
    Post.DepthOfFieldFocalDistance=(Aim-Eye).Length();
}
bool StandMix(){
    if(!StandCheck||!StandFilm||CheckFrame<=0)return false;
    int16 ProbePCM[1024];
    for(int Remain=800;Remain>0;Remain-=512){
        const int N=FMath::Min(Remain,512);
        Mixer.render(ProbePCM,N,Duel.cheer,Title,Duel.phase,Paused,Muted);
        MixVoices(ProbePCM,N);
        if(StandWindow(CheckFrame)){
            ProofAudio.Append(reinterpret_cast<const uint8*>(ProbePCM),4*N);
            StandSamples+=N;
        }
    }
    if(CheckFrame==StandEnd()-1)SaveProofAudio(StandEncore?TEXT("StandEncoreFilm"):TEXT("StandFilm"));
    return true;
}
#endif
