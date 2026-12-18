// Included inside FArenaRuntime only for development builds. Exercise the
// live detached limb, feet, impact and recovery. Never spawn a test collider.
struct FTripReview {
    using Sensor=Sand::FootTrip;
    static constexpr int Stage=175,Start=205,Span=427;
    int owner=-1,slot=-1,contacts=0,first=-1,rose=-1;
    int walker=0,chase=-1,control=0;
    bool stumbled=false;
    Sand::V roseAt{};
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
    float previous=0,travel=0,ahead=0,arrivalSpeed=0;
    bool ready=false,down=false,fall=false,recovered=false,clean=true;

    int keys(Sand::Game& g,const Sensor& solver,int sample,int n,const Sand::V* shield=nullptr,bool npc=false){
        using namespace Sand;
        const bool other=npc||(sample&1);
        if(!n){
            *this={};
            const bool deck=!npc&&sample>=2;
            if(deck&&sample>=4)control=sample-3;
            g.playerView=g.field=true;g.requestEntry=false;
            g.series=deck?Series::Story:Series::Classic;g.level=deck?8:(npc&&sample?4:1);
            g.climate.forced=Climate::Clear;g.round();g.think=99;
            g.a.mounted=g.b.mounted=false;
            g.b.root=99;g.yaw=0;g.a.face={1,0,0};g.b.face={-1,0,0};
            g.a.p={other?-5.f:0.f,0,deck?DeckZ:0};
            g.b.p={other?0.f:8.f,0,g.a.p.z};
            owner=Sensor::actor(g,other?g.b:g.a);
            walker=npc?owner:0;
            if(owner>=0)slot=owner*Sensor::Parts+Sensor::ShieldArm;
        }
        if(n==40){
            auto& donor=other?g.b:g.a;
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
            // A runner missing their own shield arm keeps the direction
            // of the release. Cross someone else's debris from its side.
            const V release=Sensor::flat(g.a.push);
            if(!other&&g.a.severed&&!g.card.bridge()&&release.len()>.1f)
                route=release.unit();
            if(npc){
                // Leave an approach lane for the rival's natural lateral drift.
                const V line=start+route.right()*.20f;
                g.b.p=line-route*4.20f;g.b.p.z=floor;g.b.face=route;
                g.a.p=line+route*8.f;g.a.p.z=floor;g.a.face=route*(-1);g.a.root=99;
            }else{
                // Cross the same resting shape on a committed step. The older
                // bridge path is retained for glancing and no-contact controls.
                const bool crossDeck=g.card.bridge()&&!control;
                g.a.p=start-route*(crossDeck?3.96f:4.20f)+route.right()*(crossDeck?-.04f:.11f);
                g.a.p.z=floor;g.b.p={8,0,floor};g.a.face=route;
            }
            g.yaw=atan2f(g.a.face.y,g.a.face.x);
            g.footTurn={};g.travel={};g.dashBuild=0;
            heroSerial=g.a.touchSerial;otherSerial=g.b.touchSerial;
            ready=true;
        }
        if(npc){
            // Release the hold once. The normal AI controller supplies all
            // movement and neither foot is written by the test.
            if(ready&&n==Start){g.b.root=0;g.drift={};}
            return 0;
        }
        return ready&&first<0&&n>=Start&&n<Start+88?Sand::Forward:0;
    }
    void observe(const Sand::Game& g,const Sensor& solver,int n){
        if(!ready||n<Start)return;
        const auto& arm=solver.objects[slot].before;
        const auto& leg=solver.legs[walker];
        const auto& f=walker?g.b:g.a;
        clean&=g.phase==Sand::Fight&&g.a.hp>0&&g.b.hp>0&&
            (owner?g.b:g.a).severed&&g.a.touchSerial==heroSerial&&g.b.touchSerial==otherSerial;
        if(first<0&&arm.id==id){
            const auto center=arm.axis.at(.5f);
            drift=fmaxf(drift,(center-start).len());
            if(leg.before.id){
                ++observed;
                for(const auto& sole:leg.before.sole)for(int k=0;k<=arm.count;++k){
                    const auto& shape=arm.section(k);
                    const float gap=sqrtf(Sand::closest(sole,shape).dist2)-sole.radius-shape.radius;
                    if(gap<minGap){minGap=gap;nearest=n;}
                }
            }
        }
        if(leg.delay>previous+.01f){
            ++contacts;
            if(first<0){
                first=n;atCatch=arm.axis.at(.5f);
                ahead=Sand::dot(f.p-atCatch,route);arrivalSpeed=f.speed;
                fall=arm.id==id&&f.trauma.falling()&&f.knock>0;
                stumbled=arm.id==id&&!fall&&f.slow>0&&f.stun>0;
            }
        }
        previous=leg.delay;
        if(first<0)return;
        if(arm.id==id)travel=fmaxf(travel,(arm.axis.at(.5f)-atCatch).len());
        down|=f.trauma.low>.80f;
        if(down&&!f.trauma.falling()&&!f.knock&&f.freeToAct()&&!recovered){
            rose=n;recovered=true;roseAt=f.p;
        }
        if(walker&&recovered&&chase<0&&f.speed>1.f&&Sand::dot(f.p-roseAt,route)>.10f)chase=n;
    }
    bool passed()const{
        if(control==1)return ready&&clean&&contacts==1&&stumbled&&!fall&&!down&&travel>.008f;
        if(control==2)return ready&&clean&&!contacts&&first<0&&observed>60&&minGap>0&&minGap<.15f;
        return ready&&clean&&contacts==1&&fall&&down&&recovered&&travel>.008f&&(!walker||chase>rose);
    }
} TripReview;
#ifndef BBAEBIUS_TRIP_REVIEW_ONLY
const bool RivalTripCheck=FParse::Param(FCommandLine::Get(),TEXT("ArenaRivalTripCheck"));
int TripFaults=0;
int TripKeys(){
    Title=false;Entrance=Intro=0;
    const int Frame=CheckFrame++;
    const int Which=Frame/FTripReview::Span,TickInRun=Frame%FTripReview::Span;
    const auto& DonorRig=RivalTripCheck||(Which&1)?Rival:Hero;
    if(TickInRun==FTripReview::Stage&&DonorRig.GroundShield.Released&&IsValid(DonorRig.Shield)){
        const auto GuardPoint=FFootTrips::Metres(DonorRig.Shield->GetComponentLocation());
        return TripReview.keys(Duel,Trips.Solver,Which,TickInRun,&GuardPoint,RivalTripCheck);
    }
    return TripReview.keys(Duel,Trips.Solver,Which,TickInRun,nullptr,RivalTripCheck);
}
void TripView(FVector& Eye,FVector& Aim,float& Lens,FPostProcessSettings& Post){
    const int Case=(CheckFrame-1)/FTripReview::Span,N=(CheckFrame-1)%FTripReview::Span;
    auto& Crossing=TripReview;
    // Export inputs for standalone comparisons of approach lines. This never
    // changes the live step, object pose or pass condition.
    if(Crossing.ready&&Crossing.first<0&&N>=FTripReview::Start+18&&N<=FTripReview::Start+80&&
       FParse::Param(FCommandLine::Get(),TEXT("ArenaTripSurvey"))){
        const auto& Step=Trips.Solver.legs[Crossing.walker].before;
        const auto& Arm=Trips.Solver.objects[Crossing.slot].before;
        if(Step.id&&Arm.id==Crossing.id){
            const auto& A=Step.sole[0];const auto& B=Step.sole[1];
            UE_LOG(LogTemp,Display,TEXT("TRIP_SAMPLE %d %d %.6f %.6f %.6f %.6f %.6f %.6f %.5f %.5f %.6f %.6f %.6f %.6f %.6f %.6f %.5f %.6f %.6f %.6f %.6f %.6f %.6f %.5f %.6f %.6f %.4f %.5f %d"),
                Case,N,Step.root.x,Step.root.y,Step.root.z,Step.balance.x,Step.balance.y,Step.balance.z,
                Step.load[0],Step.load[1],A.a.x,A.a.y,A.a.z,A.b.x,A.b.y,A.b.z,A.radius,
                B.a.x,B.a.y,B.a.z,B.b.x,B.b.y,B.b.z,B.radius,Duel.climate.water,Duel.climate.ice,Arm.mass,Arm.bottom,Arm.count);
            for(int K=0;K<=Arm.count;++K){
                const auto& S=Arm.section(K);
                UE_LOG(LogTemp,Display,TEXT("TRIP_SHAPE %d %d %d %.6f %.6f %.6f %.6f %.6f %.6f %.5f"),
                    Case,N,K,S.a.x,S.a.y,S.a.z,S.b.x,S.b.y,S.b.z,S.radius);
            }
        }
    }
    Crossing.observe(Duel,Trips.Solver,N);
    const auto& Walker=RivalTripCheck?Duel.b:Duel.a;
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
    const int NearFrame=FTripReview::Start+(RivalTripCheck&&!Case?62:53);
    if(N==FTripReview::Stage-1||N==NearFrame-5||N==Crossing.chase||
       (N==NearFrame+2&&Crossing.first<0)||N==Crossing.first||(Crossing.first>=0&&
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
    UE_LOG(LogTemp,Display,TEXT("ARENA_TRIP_GAIT case=%d walker=%d first=%d root_ahead_cm=%.2f speed_mps=%.3f"),
        Case,Crossing.walker,Crossing.first,Crossing.ahead*100,Crossing.arrivalSpeed);
    if(RivalTripCheck){
        UE_LOG(LogTemp,Display,TEXT("ARENA_RIVAL_TRIP case=%d walker=%d owner=%d first=%d rose=%d chase=%d passed=%d"),
            Case,Crossing.walker,Crossing.owner,Crossing.first,Crossing.rose,Crossing.chase,int(Crossing.passed()));
    }
    if(Crossing.control){
        UE_LOG(LogTemp,Display,TEXT("ARENA_TRIP_CONTROL case=%d stumble=%d no_touch=%d passed=%d"),
            Case,int(Crossing.stumbled),int(!Crossing.contacts),int(Crossing.passed()));
    }
    const bool Compare=FParse::Param(FCommandLine::Get(),TEXT("ArenaTripControls"));
    if(Case==(RivalTripCheck?1:Compare?5:3)){
        UE_LOG(LogTemp,Display,TEXT("ARENA_TRIP_END failures=%d"),TripFaults);
        FPlatformMisc::RequestExitWithStatus(false,TripFaults?5:0);
    }
}
#endif
