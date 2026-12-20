// Development only. Included in FArenaRuntime. This is a prepared loose-body
// trial, never evidence that a combat hit or an amputation was awarded.
struct FPoleScenario {
    using Hook=Sand::PoleHook;
    using V=Sand::V;
    enum Mode { Dry, Miss, Lift, Reset, GroundDry, GroundMiss, GroundLift };
    static Mode select(int index,bool ground){
        if(index<6)return Mode(index%3);
        return ground&&index<9?Mode(int(GroundDry)+index-6):Reset;
    }
    static constexpr int Ready=22,Hold=37,Fixture=12,Duration=156,Advance=5,Attempts=5;
    struct Record {V point{},axis{};float remaining=0;};
    // Development observation only. The fixture, source pose, movement
    // and verdict never depend on this independent projection.
    struct Surface {
        float mm[5]{};
        int count=0,lowest=0;
        template<class TFit>
        static Surface measure(const TFit& shape,float floor){
            static_assert(TFit::Limit==4);
            Surface out;
            if(!shape.box.valid()||shape.count<0||shape.count>TFit::Limit)return out;
            const auto& frame=shape.box;
            const auto& half=shape.half;
            float base=0;
            for(int corner=0;corner<8;++corner){
                const V p{corner&1?half.x:-half.x,corner&2?half.y:-half.y,corner&4?half.z:-half.z};
                const float z=TFit::place(frame,p).z;
                if(!corner||z<base)base=z;
            }
            out.count=1+shape.count;out.mm[0]=1000*(base-floor);
            for(int i=1;i<out.count;++i){
                const auto& s=shape.caps[i-1];
                const float z=TFit::place(frame,s.at(.5f)).z;
                const float reach=fabsf(TFit::place(frame,s.b).z-TFit::place(frame,s.a).z)*.5f+s.radius;
                out.mm[i]=1000*(z-reach-floor);
                if(out.mm[i]<out.mm[out.lowest])out.lowest=i;
            }
            return out;
        }
    };
    static constexpr int Delay=84,GroundReady=Delay+Ready,GroundEnd=Delay+Duration+36;
    Record path[GroundEnd]{};
    static constexpr int Profiles=4;
    enum class Gate { Outside, Partial, History, Low, Retreat, Glance, Jump, Candidate };
    struct Probe {
        Record previous{};
        float from=0,to=0,forward=0,length=0;
        int frame=0;
        Gate reason=Gate::Outside;
    } probe;
    int at=0,profile=0;
    float score=0;
    struct Trial {
        Mode mode=Dry;
        Sand::School kit=Sand::School::Hoplomachus;
        int age=0,number=0,samples=0,placed=0,first=0,ticks=0,released=0,settled=0;
        unsigned bout=0,id=0;
        bool clean=true;
        float hpA=0,hpB=0,spin=0,releaseZ=0,drop=0,handoff=0,bottom=10;
        V aim{};
        bool ground()const{return mode>=GroundDry;}
        int low=0,rest=0;
        bool landingShot=false;
        float baseline=0,rise=0,highest=-1,depth=0;
        // A ground fixture must already be at rest before any attack input.
        // Measure centre rise separately from clearance of the entire piece.
        void floorRead(bool held,float rotate,float speed,float z,float gap){
            if(age<=GroundReady){
                if(fabsf(gap)<.012f&&speed<.05f&&rotate<.6f)++rest;
                else rest=0;
                if(age==GroundReady){baseline=z;clean&=rest>=12;}
                return;
            }
            if(held||first||mode==GroundMiss){
                rise=fmaxf(rise,z-baseline);
                highest=fmaxf(highest,gap);
            }
        }
        void observe(bool held,float rotate,float speed,float z,float gap){
            bottom=fminf(bottom,gap);
            if(held){
                if(released||(mode!=Lift&&mode!=GroundLift)||!placed)clean=false;
                if(!first)first=age;
                ++ticks;spin=fmaxf(spin,rotate);
            }else if(first&&!released){
                released=age;releaseZ=z;handoff=speed;
            }
            if(released)drop=fmaxf(drop,releaseZ-z);
            if(ground()){
                floorRead(held,rotate,speed,z,gap);
                if((released||mode==GroundMiss)&&age>GroundReady+Hold+24&&
                   !held&&fabsf(gap)<.014f&&speed<.10f&&rotate<1.f)++settled;
                else settled=0;
            }else if(placed&&!held&&age>placed+18&&gap<.032f&&speed<.65f)++settled;
        }
        bool valid()const{
            if(!clean||samples<3||bottom<-.028f)return false;
            if(ground()){
                if(!id||!low)return false;
                if(mode==GroundDry)return !first&&!placed;
                if(placed!=Fixture||rest<12||settled<6)return false;
                if(mode==GroundMiss)return !first&&!ticks&&rise<.015f;
                return first>GroundReady+Hold&&ticks>=3&&ticks<=20&&released>first&&
                    depth>=.008f&&spin>.20f&&handoff>.025f&&rise>.020f;
            }
            if(mode==Dry)return !first&&!placed;
            if(!id||!placed||settled<3)return false;
            if(mode==Miss)return !first&&!ticks;
            return mode==Lift&&first>placed+1&&ticks>=3&&ticks<=20&&released>first&&
                   spin>.20f&&handoff>.025f&&drop>.12f;
        }
    } run;
    void begin(Sand::Game& g,Sand::School kit,Mode mode,int number=0){
        run={};run.kit=kit;run.mode=mode;run.number=number;
        probe={};
        if(mode==Dry||mode==GroundDry){profile=number;at=0;score=0;for(auto& r:path)r={};}
        g.field=g.playerView=true;
        g.extendedStory=g.requestEntry=g.endless=g.veteran=false;
        g.series=Sand::Series::Classic;g.level=1;g.purse.mace=false;
        g.climate.forced=Sand::Climate::Clear;g.round();
        g.a.school=kit;g.equipGear(g.a,1);
        g.firstView=g.freeLook=false;g.prev=0;
        g.a.p={-1,0,0};g.b.p={6,0,0};g.yaw=g.horseYaw=0;
        g.a.face={1,0,0};g.b.face={-1,0,0};
        g.parked=g.a.p;g.think=g.b.root=95;g.orbit=0;
        run.bout=g.boutId;run.hpA=g.a.hp;run.hpB=g.b.hp;
    }
    int keys(Sand::Game& g){
        ++run.age;
        if(run.mode==Reset)return 0;
        if(run.age==Fixture){
            // Explicit pre-existing injury fixture. Separate() must produce
            // the original simulated arm. Never call receive or measuredHit.
            g.b.severed=true;g.b.applyGearDamage();
        }
        // Make the whole body step into the point. Pitching a stationary
        // pole mostly moves its endpoint across, not along, the weapon.
        const int charge=profile==1?21:profile==2?29:Hold;
        const int start=Ready+(run.ground()?Delay:0);
        const int release=start+charge;
        const int strafe=profile==2?Sand::Left:profile==3?Sand::Right:0;
        int keys=run.age>=start&&run.age<release?Sand::Light:0;
        if(run.ground()&&run.age>Delay&&run.age<release+50)keys|=Sand::Crouch;
        if(run.age>=release-16&&run.age<release+20)keys|=Sand::Forward|strafe;
        return keys;
    }
    bool intact(const Sand::Game& g)const{
        return g.boutId==run.bout&&g.phase==Sand::Fight&&g.traceMelee&&
            g.a.school==run.kit&&!g.a.weapon&&!g.a.gear.weaponBroken&&g.a.gear.weaponId&&
            g.a.hp==run.hpA&&g.b.hp==run.hpB&&!g.a.touchSerial&&!g.b.touchSerial&&
            g.a.swingSerial<=1&&g.b.severed==(run.mode!=Reset&&run.age>=Fixture);
    }
    void measure(const Hook::Sample& actual,V tip){
        auto& t=run;
        ++t.samples;
        if(t.age<1||t.age>=(t.ground()?GroundEnd:Duration))return;
        const auto prev=probe.previous;
        const auto window=actual.motion.window(prev.remaining,actual.remaining);
        const V delta=tip-prev.point;
        const float forward=Sand::dot(delta,actual.grip.z);
        const float length=delta.len();
        const bool adjacent=probe.frame+1==t.age;
        probe={{tip,actual.grip.z,actual.remaining},window.from,window.to,forward,length,t.age,Gate::Outside};
        if(t.mode==Dry||t.mode==GroundDry)path[t.age]=probe.previous;
        if(!window.valid())return;
        if(t.ground()&&tip.z>=.060f&&tip.z<=.130f)++t.low;
        if(window.from>.12f||window.to<.88f){probe.reason=Gate::Partial;return;}
        if(!adjacent||t.age<=Advance||!path[t.age-Advance].remaining){probe.reason=Gate::History;return;}
        if(t.ground()?tip.z<.060f||tip.z>.13f||prev.point.z>.13f:tip.z<.60f){
            probe.reason=Gate::Low;return;
        }
        if(forward<.007f){probe.reason=Gate::Retreat;return;}
        if(forward<.48f*length){probe.reason=Gate::Glance;return;}
        if(length>.19f){probe.reason=Gate::Jump;return;}
        probe.reason=Gate::Candidate;
        if(t.mode!=Dry&&t.mode!=GroundDry)return;
        const float quality=forward/length/(1+12*fabsf(forward-(t.ground()?.012f:.045f)));
        if(quality>score){score=quality;at=t.age;}
    }
    // The empty low pass fixes one strip of ground. Only the lateral
    // coordinate changes for the miss. No tracking or live grip is read.
    bool floorSetup(V half,V& center){
        if((run.mode!=GroundMiss&&run.mode!=GroundLift)||run.age!=Fixture||run.placed||
           at<=GroundReady+Hold||at>=GroundEnd||!path[at-1].remaining||!path[at].remaining)return false;
        run.aim=Sand::mix(path[at-1].point,path[at].point,.25f);
        center={run.aim.x+half.x,run.aim.y+(run.mode==GroundMiss?half.z+.55f:.03f),half.y+.04f};
        run.placed=run.age;
        return true;
    }
    // Select a ballistic starting position once from the dry pass. Do
    // not reposition the body during the sweep or hook it in the fixture.
    bool launch(V tip,V half,float gravity,V& center,V& velocity,V& axis,V& across){
        if(run.ground()||run.mode==Dry||run.mode==Reset||run.placed||at<=Advance||
           run.age!=at-Advance||!(gravity>0&&gravity<30))return false;
        const V offset=tip-path[run.age].point;
        if(offset.len()>.25f)return false;
        constexpr float fractions[Attempts]={.36f,.64f,.18f,.78f,.46f};
        const float fraction=fractions[run.number];
        const float seconds=(Advance-1+fraction)/60.f;
        axis=path[at].axis;across=Sand::cross(Sand::Up,axis).unit();
        if(across.len()<.99f)return false;
        const float side=run.mode==Miss?half.z+.90f:(run.number&1?-.26f:.26f)*half.z;
        run.aim=Sand::mix(path[at-1].point,path[at].point,fraction)+offset;
        const float adjust=run.number==2?-.020f:run.number==3?.020f:0.f;
        center=run.aim+axis*(half.x+adjust)+across*side-Sand::Up*(.5f*gravity*seconds*seconds);
        velocity=Sand::Up*(gravity*seconds);
        run.placed=run.age;
        return true;
    }
};

#ifndef BBAEBIUS_POLE_SCENARIO_ONLY
bool PoleCheck=FParse::Param(FCommandLine::Get(),TEXT("ArenaPoleCheck"));
bool PoleGround=FParse::Param(FCommandLine::Get(),TEXT("ArenaPoleGround"));
FPoleScenario PoleRun;
int PoleCase=0,PoleAttempt=0,PolePasses=0,PoleFaults=0,PoleShots=0,PoleFiles=0,PoleWait=0;
bool PoleNext=false,PoleDone=false;
FString PoleDir,PoleFile;

void PoleFinish(){
    if(PoleDone)return;
    PoleDone=true;
    if(PolePasses!=(PoleGround?9:6)||PoleShots<8||PoleFiles!=PoleShots)++PoleFaults;
    UE_LOG(LogTemp,Display,TEXT("ARENA_POLE_END fixture=1 cases=%d captures=%d written=%d failures=%d"),
        PolePasses,PoleShots,PoleFiles,PoleFaults);
    FPlatformMisc::RequestExitWithStatus(false,PoleFaults?7:0);
}
int PoleKeys(){
    Title=false;Entrance=Intro=0;
    if(PoleDone)return 0;
    if(!CheckFrame){
        PoleDir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/
            TEXT("PoleCheck")/FGuid::NewGuid().ToString());
        UE_LOG(LogTemp,Display,TEXT("ARENA_POLE_BEGIN pre_detached_arm_fixture=1 forced_hits=0 placement_once=1 dir=%s"),*PoleDir);
        if(!IFileManager::Get().MakeDirectory(*PoleDir,true)){++PoleFaults;PoleFinish();return 0;}
    }
    if(!PoleFile.IsEmpty()){
        if(IFileManager::Get().FileSize(*PoleFile)>128){++PoleFiles;PoleFile.Reset();}
        else if(++PoleWait>12){++PoleFaults;PoleFile.Reset();}
    }
    if(!CheckFrame||PoleNext){
        PoleNext=false;
        const auto Mode=FPoleScenario::select(PoleCase,PoleGround);
        const auto Kit=PoleCase<3||Mode>=FPoleScenario::GroundDry?Sand::School::Hoplomachus:Sand::School::Retiarius;
        PoleRun.begin(Duel,Kit,Mode,PoleAttempt);
        Director.First=false;Director.Fresh=true;
    }
    ++CheckFrame;
    return PoleRun.keys(Duel);
}
void PoleShot(const TCHAR* Label){
    if(!PoleFile.IsEmpty()){++PoleFaults;return;}
    PoleFile=PoleDir/FString::Printf(TEXT("Fixture_%d_%d_%s_%03d.png"),
        PoleCase,PoleAttempt,Label,PoleRun.run.age);
    ++PoleShots;PoleWait=0;
    FScreenshotRequest::RequestScreenshot(PoleFile,false,false);
}
void PoleView(FPerformer& Opponent,FVector& Eye,FVector& Aim,float& Lens,FPostProcessSettings& Post){
    if(PoleDone)return;
    using Scenario=FPoleScenario;
    auto& T=PoleRun.run;
    const auto& Lane=PoleHook.Lanes[0];
    const auto& Actual=Lane.State.prior;
    T.clean&=PoleRun.intact(Duel);
    if(T.age==1)T.clean&=!Lane.State.held&&!Opponent.Pieces;
    if(T.mode==Scenario::Reset){
        if(T.age>=3&&PoleFile.IsEmpty()){
            if(!T.clean||Lane.State.held||Opponent.Pieces)++PoleFaults;
            PoleFinish();
        }
        return;
    }
    auto* Body=Cast<UBoxComponent>(Opponent.Wounds[Sand::Arm].Loose.Get());
    if(T.age>=Scenario::Fixture){
        if(!Body||!Body->IsRegistered()||!Body->IsSimulatingPhysics()||Body->GetAttachParent()||
           Opponent.Pieces!=1||!Opponent.Skin||Body->GetOwner()!=Opponent.Skin->GetOwner()){
            ++PoleFaults;PoleFinish();return;
        }
        if(!T.id)T.id=Body->GetUniqueID();
        T.clean&=T.id==Body->GetUniqueID()&&FMath::Abs(Body->GetMass()-3.8f)<.10f;
        Sand::V Start{};
        if(PoleRun.floorSetup(FFallingWeapon::Point(Body->GetScaledBoxExtent()),Start)){
            // Only the initial transform is prepared. Keep Separate's velocity,
            // mass, gravity, CCD and collisions. Never reposition it again.
            const auto R=FRotationMatrix::MakeFromXZ(FVector(1,0,0),FVector(0,1,0)).ToQuat();
            Body->SetWorldLocationAndRotation(WorldPoint(Start),R,false,nullptr,ETeleportType::TeleportPhysics);
            UE_LOG(LogTemp,Display,TEXT("ARENA_POLE_FLOOR_SETUP case=%d frame=%d part=%u pilot=%d start_m=(%.4f %.4f %.4f)"),
                PoleCase,T.age,T.id,PoleRun.at,Start.x,Start.y,Start.z);
        }
    }
    if(Actual.swing&&Hero.Sword){
        Sand::FallingBlade::Frame Shape;
        Sand::FallingBlade::weapon(Shape,T.kit,false);
        Sand::V Tip{};
        for(int K=0;K<=Shape.extras;++K){
            const auto End=Shape.edge(K).b;
            const auto Display=FFallingWeapon::Point(Hero.Sword->GetComponentTransform().TransformPosition(WorldPoint(End)));
            T.clean&=(Display-Sand::PoleHook::world(Actual.grip,End)).len()<.003f;
            if(!K)Tip=Display;
        }
        T.clean&=Duel.a.move==Sand::Thrust&&Actual.motion.line==Sand::AttackMotion::Line::Point&&
            Actual.bout==T.bout&&Actual.swing==1&&Actual.weapon==Duel.a.gear.weaponId&&
            Hero.Kit==T.kit&&Actual.kit==T.kit&&Actual.mesh==Hero.Sword->GetUniqueID()&&
            Hero.Sword->GetAttachParent()==Hero.Skin&&Hero.Sword->IsVisible();
        if(T.ground())T.clean&=Duel.a.posture.pose.duck>.99f;
        PoleRun.measure(Actual,Tip);
        if(Actual.remaining<.51f&&Actual.remaining>.26f){
            const auto& ProbeData=PoleRun.probe;
            UE_LOG(LogTemp,Display,TEXT("ARENA_POLE_PATH case=%d profile=%d age=%d remaining=%.4f window=%.3f..%.3f forward_mm=%.2f travel_mm=%.2f tip=(%.3f %.3f %.3f) gate=%d pick=%d"),
                PoleCase,PoleRun.profile,T.age,Actual.remaining,ProbeData.from,ProbeData.to,
                ProbeData.forward*1000,ProbeData.length*1000,Tip.x,Tip.y,Tip.z,int(ProbeData.reason),PoleRun.at);
        }
        Sand::V Center{},Velocity{},Axis{},Across{};
        if(Body&&PoleRun.launch(Tip,FFallingWeapon::Point(Body->GetScaledBoxExtent()),
            -.01f*Body->GetWorld()->GetGravityZ(),Center,Velocity,Axis,Across)){
            // Exactly once, five ticks before the calibrated crossing. The
            // production continuity check rejects this discontinuity.
            const auto Rotation=FRotationMatrix::MakeFromXZ(WorldPoint(Axis),WorldPoint(Across)).ToQuat();
            Body->SetWorldLocationAndRotation(WorldPoint(Center),Rotation,false,nullptr,ETeleportType::TeleportPhysics);
            Body->SetPhysicsLinearVelocity(WorldPoint(Velocity));
            Body->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
            Body->WakeAllRigidBodies();
            UE_LOG(LogTemp,Display,TEXT("ARENA_POLE_FIXTURE case=%d attempt=%d age=%d target=%d part=%u mass=%.2f pos_m=(%.3f %.3f %.3f) vz_mps=%.3f"),
                PoleCase,PoleAttempt,T.age,PoleRun.at,T.id,Body->GetMass(),Center.x,Center.y,Center.z,Velocity.z);
        }
    }
    if(Lane.State.held&&(!Body||!T.placed||Lane.State.held!=T.id||Lane.Pinned.Get()!=Body))T.clean=false;
    Aim=WorldPoint(T.placed?T.aim:Sand::V{1.27f,0,1.22f});
    if(Body&&T.placed){
        const auto Piece=FFootTrips::ReadBody(Body);
        const auto Position=Body->GetComponentLocation();
        const bool Held=Lane.State.held!=0;
        if(Held)T.clean&=PoleHook.Held(Body);
        if(Held&&T.ground())T.depth=fmaxf(T.depth,Lane.State.depth);
        if(T.age<=PoleRun.at+8&&(!T.ground()||T.age>=PoleRun.at-8)){
            const auto Tip=PoleRun.probe.previous.point;
            const auto Local=Body->GetComponentTransform().InverseTransformPosition(WorldPoint(Tip));
            UE_LOG(LogTemp,Display,TEXT("ARENA_POLE_PART case=%d attempt=%d age=%d local_cm=(%.2f %.2f %.2f) held=%d spent=%d"),
                PoleCase,PoleAttempt,T.age,Local.X,Local.Y,Local.Z,int(Held),int(Lane.State.usedBout==T.bout));
        }
        T.observe(Held,float(Body->GetPhysicsAngularVelocityInRadians().Size()),
            float(Body->GetPhysicsLinearVelocity().Size()*.01),float(Position.Z*.01),Piece.bottom);
        static const bool SurfaceProbe=FParse::Param(FCommandLine::Get(),TEXT("ArenaLooseProbe"));
        if(SurfaceProbe&&(T.age==T.placed||T.age==T.first||T.age==T.released||
           (T.ground()&&T.age==Scenario::GroundReady)||
           (T.first&&!T.landingShot&&T.settled==(T.ground()?6:1))||
           T.age==(T.ground()?Scenario::GroundEnd:Scenario::Duration))){
            const auto Measurement=Scenario::Surface::measure(FLooseFit::Read(Body),0.f);
            UE_LOG(LogTemp,Display,TEXT("ARENA_POLE_SURFACE case=%d age=%d part=%u count=%d lowest=%d min_mm=%.2f sensor_mm=%.2f root_mm=%.2f caps_mm=(%.2f %.2f %.2f %.2f)"),
                PoleCase,T.age,T.id,Measurement.count,Measurement.lowest,Measurement.mm[Measurement.lowest],
                Piece.bottom*1000.,Measurement.mm[0],Measurement.mm[1],Measurement.mm[2],Measurement.mm[3],Measurement.mm[4]);
        }
        if(T.first)Aim=FMath::Lerp(Aim,Position,T.released?.76:.40);
        if(T.ground()&&T.age==Scenario::GroundReady)PoleShot(TEXT("settled_before"));
        if((T.mode==Scenario::Miss||T.mode==Scenario::GroundMiss)&&T.age==PoleRun.at)PoleShot(TEXT("miss"));
        if(T.first==T.age)PoleShot(TEXT("caught"));
        if(Held&&T.first&&T.age==T.first+7)PoleShot(TEXT("swing"));
        if(T.released==T.age)PoleShot(TEXT("free"));
        if(T.first&&T.settled==(T.ground()?6:1)&&!T.landingShot){
            PoleShot(TEXT("ground"));T.landingShot=true;
        }
    }
    Eye=Aim+FVector(-95,-212,49);Lens=49;
    Post.DepthOfFieldFstop=12;Post.DepthOfFieldFocalDistance=(Aim-Eye).Length();
    if(T.age<(T.ground()?Scenario::GroundEnd:Scenario::Duration))return;
    const bool Passed=T.valid()&&PoleRun.at>0&&Duel.a.swingSerial==1;
    UE_LOG(LogTemp,Display,TEXT("ARENA_POLE_CASE case=%d attempt=%d pilot_tick=%d part=%u samples=%d placed=%d first=%d held=%d release=%d spin=%.2f speed=%.3f drop_cm=%.2f low_cm=%.2f settled=%d clean=%d pass=%d"),
        PoleCase,PoleAttempt,PoleRun.at,T.id,T.samples,T.placed,T.first,T.ticks,T.released,
        T.spin,T.handoff,T.drop*100,T.bottom*100,T.settled,int(T.clean),int(Passed));
    if(T.ground())UE_LOG(LogTemp,Display,TEXT("ARENA_POLE_FLOOR case=%d before=%d low=%d depth_mm=%.1f rise_cm=%.2f clearance_cm=%.2f after=%d pass=%d"),
        PoleCase,T.rest,T.low,T.depth*1000,T.rise*100,(T.highest<-.5f?0.f:T.highest*100),T.settled,int(Passed));
    if(Passed){++PolePasses;++PoleCase;PoleAttempt=0;PoleNext=true;return;}
    if(T.mode==Scenario::Dry&&!PoleRun.at&&T.valid()&&Duel.a.swingSerial==1&&
       ++PoleAttempt<Scenario::Profiles){
        PoleNext=true;return;
    }
    if(T.mode==Scenario::Lift&&T.clean&&T.placed&&!T.first&&++PoleAttempt<Scenario::Attempts){
        PoleNext=true;return;
    }
    ++PoleFaults;PoleFinish();
}
#endif
