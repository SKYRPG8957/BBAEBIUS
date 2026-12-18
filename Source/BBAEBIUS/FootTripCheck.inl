// Included inside FArenaRuntime only for development builds. Exercise the
// live detached limb, feet, impact and recovery. Never spawn a test collider.
struct FTripReview {
    using Sensor=Sand::FootTrip;
    static constexpr int Stage=175,Start=205,Span=427;
    int owner=-1,slot=-1,contacts=0,first=-1,rose=-1;
    unsigned id=0,heroSerial=0,otherSerial=0;
    Sand::V start{};
    float previous=0,travel=0;
    bool ready=false,down=false,fall=false,recovered=false,clean=true;

    int keys(Sand::Game& g,const Sensor& solver,int sample,int n){
        using namespace Sand;
        if(!n){
            *this={};
            const bool deck=(sample&2)!=0;
            g.playerView=g.field=true;g.requestEntry=false;
            g.series=deck?Series::Story:Series::Classic;g.level=deck?8:1;
            g.climate.forced=Climate::Clear;g.round();g.think=99;
            g.a.mounted=g.b.mounted=false;
            g.b.root=99;g.yaw=0;g.a.face={1,0,0};g.b.face={-1,0,0};
            g.a.p={(sample&1)?-5.f:0.f,0,deck?DeckZ:0};
            g.b.p={(sample&1)?0.f:8.f,0,g.a.p.z};
            owner=Sensor::actor(g,(sample&1)?g.b:g.a);
            if(owner>=0)slot=owner*Sensor::Parts+Sensor::ShieldArm;
        }
        if(n==40){
            auto& donor=(sample&1)?g.b:g.a;
            donor.push=donor.face;
            donor.receive(Slash,Arm,1,1,false);
            donor.receive(Slash,Arm,1,1,false);
            g.detach(donor,donor.push*.94f);
        }
        if(n==Stage&&slot>=0){
            const auto& arm=solver.objects[slot];
            if(arm.age<.20f||!arm.before.id||solver.bout!=g.boutId)return 0;
            id=arm.before.id;start=arm.before.axis.at(.5f);
            const float floor=g.card.bridge()?DeckZ:0;
            // Stage the actors once, half a second before the run. The
            // measured body is never moved or reoriented by this fixture.
            g.a.p={start.x-4.20f,start.y+.11f,floor};
            g.b.p={8,0,floor};g.a.face={1,0,0};g.yaw=0;
            g.footTurn={};g.travel={};g.dashBuild=0;
            heroSerial=g.a.touchSerial;otherSerial=g.b.touchSerial;
            ready=true;
        }
        return ready&&first<0&&n>=Start&&n<Start+88?Sand::Forward:0;
    }
    void observe(const Sand::Game& g,const Sensor& solver,int n){
        if(!ready||n<Start)return;
        const auto& arm=solver.objects[slot].before;
        const auto& leg=solver.legs[0];
        const auto& f=g.a;
        clean&=g.phase==Sand::Fight&&g.a.hp>0&&g.b.hp>0&&
            (owner?g.b:g.a).severed&&f.touchSerial==heroSerial&&g.b.touchSerial==otherSerial;
        if(leg.delay>previous+.01f){
            ++contacts;
            if(first<0){
                first=n;
                fall=arm.id==id&&f.trauma.falling()&&f.knock>0;
            }
        }
        previous=leg.delay;
        if(first<0)return;
        if(arm.id==id)travel=fmaxf(travel,(arm.axis.at(.5f)-start).len());
        down|=f.trauma.low>.80f;
        if(down&&!f.trauma.falling()&&!f.knock&&f.freeToAct()&&!recovered){
            rose=n;recovered=true;
        }
    }
    bool passed()const{
        return ready&&clean&&contacts==1&&fall&&down&&recovered&&travel>.008f;
    }
} TripReview;
#ifndef BBAEBIUS_TRIP_REVIEW_ONLY
int TripFaults=0;
int TripKeys(){
    Title=false;Entrance=Intro=0;
    const int Frame=CheckFrame++;
    return TripReview.keys(Duel,Trips.Solver,Frame/FTripReview::Span,Frame%FTripReview::Span);
}
void TripView(FVector& Eye,FVector& Aim,float& Lens,FPostProcessSettings& Post){
    const int Case=(CheckFrame-1)/FTripReview::Span,N=(CheckFrame-1)%FTripReview::Span;
    auto& Crossing=TripReview;
    Crossing.observe(Duel,Trips.Solver,N);
    const auto& Walker=Duel.a;
    const auto& Watch=N<FTripReview::Stage&&(Case&1)?Duel.b:Walker;
    Aim=WorldPoint(Watch.p)+FVector(38,0,73-41*Walker.trauma.low);
    Eye=Aim+FVector(-113,-264,63);
    Lens=58;
    Post.DepthOfFieldFstop=12;
    Post.DepthOfFieldFocalDistance=(Eye-Aim).Length();
    if(N==FTripReview::Stage-1||N==Crossing.first||(Crossing.first>=0&&
       (N==Crossing.first+8||N==Crossing.first+33))||N==Crossing.rose){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/
            FString::Printf(TEXT("FootTrip_%d_%03d.png"),Case,N),false,false);
    }
    if(N!=FTripReview::Span-1)return;
    if(!Crossing.passed())++TripFaults;
    UE_LOG(LogTemp,Display,TEXT("ARENA_TRIP_CASE case=%d bout=%u owner=%d deck=%d ready=%d contacts=%d fall=%d down=%d rose=%d clean=%d travel_cm=%.2f passed=%d"),
        Case,Duel.boutId,Crossing.owner,int(Duel.card.bridge()),int(Crossing.ready),Crossing.contacts,
        int(Crossing.fall),int(Crossing.down),Crossing.rose,int(Crossing.clean),Crossing.travel*100,int(Crossing.passed()));
    if(Case==3){
        UE_LOG(LogTemp,Display,TEXT("ARENA_TRIP_END failures=%d"),TripFaults);
        FPlatformMisc::RequestExitWithStatus(false,TripFaults?5:0);
    }
}
#endif
