// Included inside FArenaRuntime only for development builds. Exercise the
// live detached limb, feet, impact and recovery. Never spawn a test collider.
struct FTripReview {
    using Sensor=Sand::FootTrip;
    static constexpr int Stage=175,Start=205,Span=427;
    int owner=-1,slot=-1,contacts=0,first=-1,rose=-1;
    unsigned id=0,heroSerial=0,otherSerial=0;
    Sand::V start{},atCatch{},route{1,0,0};
    int observed=0,nearest=-1;
    float minGap=100.f,drift=0;
    // The runner crosses the resting arm broadside. When the shield fell
    // nearby, approach from the open side. Never reposition either body.
    static Sand::V approach(const Sensor::Piece& part,bool deck,const Sand::V* shield){
        using namespace Sand;
        const V length=Sensor::flat(part.axis.b-part.axis.a);
        if(deck||length.len()<.05f)return {1,0,0};
        V line=length.unit().right();
        if(line.x<0)line=line*(-1);
        if(shield&&Sensor::valid(*shield)&&dot(*shield-part.axis.at(.5f),line)<0)line=line*(-1);
        return line;
    }
    float previous=0,travel=0;
    bool ready=false,down=false,fall=false,recovered=false,clean=true;

    int keys(Sand::Game& g,const Sensor& solver,int sample,int n,const Sand::V* shield=nullptr){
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
            route=approach(arm.before,g.card.bridge(),shield);
            g.a.p=start-route*4.20f+route.right()*.11f;
            g.a.p.z=floor;g.b.p={8,0,floor};g.a.face=route;g.yaw=atan2f(route.y,route.x);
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
        if(first<0&&arm.id==id){
            const auto center=arm.axis.at(.5f);
            drift=fmaxf(drift,(center-start).len());
            if(leg.before.id){
                ++observed;
                for(const auto& sole:leg.before.sole){
                    const float gap=sqrtf(Sand::closest(sole,arm.axis).dist2)-sole.radius-arm.axis.radius;
                    if(gap<minGap){minGap=gap;nearest=n;}
                }
            }
        }
        if(leg.delay>previous+.01f){
            ++contacts;
            if(first<0){
                first=n;atCatch=arm.axis.at(.5f);
                fall=arm.id==id&&f.trauma.falling()&&f.knock>0;
            }
        }
        previous=leg.delay;
        if(first<0)return;
        if(arm.id==id)travel=fmaxf(travel,(arm.axis.at(.5f)-atCatch).len());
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
    const int Which=Frame/FTripReview::Span,TickInRun=Frame%FTripReview::Span;
    const auto& DonorRig=(Which&1)?Rival:Hero;
    if(TickInRun==FTripReview::Stage&&DonorRig.GroundShield.Released&&IsValid(DonorRig.Shield)){
        const auto GuardPoint=FFootTrips::Metres(DonorRig.Shield->GetComponentLocation());
        return TripReview.keys(Duel,Trips.Solver,Which,TickInRun,&GuardPoint);
    }
    return TripReview.keys(Duel,Trips.Solver,Which,TickInRun);
}
void TripView(FVector& Eye,FVector& Aim,float& Lens,FPostProcessSettings& Post){
    const int Case=(CheckFrame-1)/FTripReview::Span,N=(CheckFrame-1)%FTripReview::Span;
    auto& Crossing=TripReview;
    Crossing.observe(Duel,Trips.Solver,N);
    const auto& Walker=Duel.a;
    const auto& Watch=N<FTripReview::Stage&&(Case&1)?Duel.b:Walker;
    const Sand::V Sight=Crossing.route;
    Sand::V Target=Watch.p+Sight*.18f;
    if(N<FTripReview::Stage&&Crossing.slot>=0){
        const auto& FallenPart=Trips.Solver.objects[Crossing.slot].before;
        if(FallenPart.id)Target=Sand::mix(Watch.p,FallenPart.axis.at(.5f),.50f);
    }
    Target.z=Watch.p.z+.87f-.49f*Walker.trauma.low;
    Aim=WorldPoint(Target);
    Eye=Aim+WorldPoint(Sight*(-1.13f)-Sight.right()*3.48f+Sand::Up*.76f);
    Lens=58;
    Post.DepthOfFieldFstop=12;
    Post.DepthOfFieldFocalDistance=(Eye-Aim).Length();
    if(N==FTripReview::Stage-1||N==FTripReview::Start+48||
       (N==FTripReview::Start+55&&Crossing.first<0)||N==Crossing.first||(Crossing.first>=0&&
       (N==Crossing.first+8||N==Crossing.first+33))||N==Crossing.rose){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/
            FString::Printf(TEXT("FootTrip_%d_%03d.png"),Case,N),false,false);
    }
    if(N!=FTripReview::Span-1)return;
    if(!Crossing.passed())++TripFaults;
    UE_LOG(LogTemp,Display,TEXT("ARENA_TRIP_ROUTE case=%d samples=%d near_frame=%d gap_cm=%.2f drift_cm=%.2f x=%.3f y=%.3f"),
        Case,Crossing.observed,Crossing.nearest,Crossing.minGap*100,Crossing.drift*100,
        Crossing.route.x,Crossing.route.y);
    UE_LOG(LogTemp,Display,TEXT("ARENA_TRIP_CASE case=%d bout=%u owner=%d deck=%d ready=%d contacts=%d fall=%d down=%d rose=%d clean=%d travel_cm=%.2f passed=%d"),
        Case,Duel.boutId,Crossing.owner,int(Duel.card.bridge()),int(Crossing.ready),Crossing.contacts,
        int(Crossing.fall),int(Crossing.down),Crossing.rose,int(Crossing.clean),Crossing.travel*100,int(Crossing.passed()));
    if(Case==3){
        UE_LOG(LogTemp,Display,TEXT("ARENA_TRIP_END failures=%d"),TripFaults);
        FPlatformMisc::RequestExitWithStatus(false,TripFaults?5:0);
    }
}
#endif
