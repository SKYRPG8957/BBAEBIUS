// Development only. Included in FArenaRuntime. This is a prepared loose-body
// trial, never evidence that a combat hit or an amputation was awarded.
struct FPoleScenario {
    using Hook=Sand::PoleHook;
    using V=Sand::V;
    enum Mode { Dry, Miss, Lift, Reset };
    static constexpr int Ready=22,Hold=37,Fixture=12,Duration=156,Advance=5,Attempts=5;
    struct Record {V point{},axis{};float remaining=0;};
    Record path[Duration]{};
    int at=0;
    float score=0;
    struct Trial {
        Mode mode=Dry;
        Sand::School kit=Sand::School::Hoplomachus;
        int age=0,number=0,samples=0,placed=0,first=0,ticks=0,released=0,settled=0;
        unsigned bout=0,id=0;
        bool clean=true;
        float hpA=0,hpB=0,spin=0,releaseZ=0,drop=0,handoff=0,bottom=10;
        V aim{};
        void observe(bool held,float rotate,float speed,float z,float gap){
            bottom=fminf(bottom,gap);
            if(held){
                if(released||mode!=Lift||!placed)clean=false;
                if(!first)first=age;
                ++ticks;spin=fmaxf(spin,rotate);
            }else if(first&&!released){
                released=age;releaseZ=z;handoff=speed;
            }
            if(released)drop=fmaxf(drop,releaseZ-z);
            if(placed&&!held&&age>placed+18&&gap<.032f&&speed<.65f)++settled;
        }
        bool valid()const{
            if(!clean||samples<3||bottom<-.028f)return false;
            if(mode==Dry)return !first&&!placed;
            if(!id||!placed||settled<3)return false;
            if(mode==Miss)return !first&&!ticks;
            return mode==Lift&&first>placed+1&&ticks>=3&&ticks<=20&&released>first&&
                   spin>.20f&&handoff>.025f&&drop>.12f;
        }
    } run;
    void begin(Sand::Game& g,Sand::School kit,Mode mode,int number=0){
        run={};run.kit=kit;run.mode=mode;run.number=number;
        if(mode==Dry){at=0;score=0;for(auto& r:path)r={};}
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
        return run.age>=Ready&&run.age<Ready+Hold?Sand::Heavy:0;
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
        if(t.mode!=Dry||t.age<1||t.age>=Duration)return;
        path[t.age]={tip,actual.grip.z,actual.remaining};
        const auto prev=path[t.age-1];
        const auto window=actual.motion.window(prev.remaining,actual.remaining);
        if(!window.valid()||window.from>.12f||window.to<.88f||
           t.age<=Advance||!path[t.age-Advance].remaining||tip.z<.60f)return;
        const V delta=tip-prev.point;
        const float forward=Sand::dot(delta,actual.grip.z);
        if(forward<.007f||forward<.48f*delta.len()||delta.len()>.19f)return;
        const float quality=forward/delta.len()/(1+12*fabsf(forward-.045f));
        if(quality>score){score=quality;at=t.age;}
    }
    // Select a ballistic starting position once from the dry pass. Do
    // not reposition the body during the sweep or hook it in the fixture.
    bool launch(V tip,V half,float gravity,V& center,V& velocity,V& axis,V& across){
        if(run.mode==Dry||run.mode==Reset||run.placed||at<=Advance||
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
FPoleScenario PoleRun;
int PoleCase=0,PoleAttempt=0,PolePasses=0,PoleFaults=0,PoleShots=0,PoleFiles=0,PoleWait=0;
bool PoleNext=false,PoleDone=false;
FString PoleDir,PoleFile;

void PoleFinish(){
    if(PoleDone)return;
    PoleDone=true;
    if(PolePasses!=6||PoleShots<8||PoleFiles!=PoleShots)++PoleFaults;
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
        const auto Kit=PoleCase<3?Sand::School::Hoplomachus:Sand::School::Retiarius;
        const auto Mode=PoleCase==6?FPoleScenario::Reset:FPoleScenario::Mode(PoleCase%3);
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
        PoleRun.measure(Actual,Tip);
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
        T.observe(Held,float(Body->GetPhysicsAngularVelocityInRadians().Size()),
            float(Body->GetPhysicsLinearVelocity().Size()*.01),float(Position.Z*.01),Piece.bottom);
        if(T.first)Aim=FMath::Lerp(Aim,Position,T.released?.76:.40);
        if(T.mode==Scenario::Miss&&T.age==PoleRun.at)PoleShot(TEXT("miss"));
        if(T.first==T.age)PoleShot(TEXT("caught"));
        if(T.released==T.age)PoleShot(TEXT("free"));
        if(T.first&&T.settled==1)PoleShot(TEXT("ground"));
    }
    Eye=Aim+FVector(-95,-212,49);Lens=49;
    Post.DepthOfFieldFstop=12;Post.DepthOfFieldFocalDistance=(Aim-Eye).Length();
    if(T.age<Scenario::Duration)return;
    const bool Passed=T.valid()&&PoleRun.at>0&&Duel.a.swingSerial==1;
    UE_LOG(LogTemp,Display,TEXT("ARENA_POLE_CASE case=%d attempt=%d pilot_tick=%d part=%u samples=%d placed=%d first=%d held=%d release=%d spin=%.2f speed=%.3f drop_cm=%.2f low_cm=%.2f settled=%d clean=%d pass=%d"),
        PoleCase,PoleAttempt,PoleRun.at,T.id,T.samples,T.placed,T.first,T.ticks,T.released,
        T.spin,T.handoff,T.drop*100,T.bottom*100,T.settled,int(T.clean),int(Passed));
    if(Passed){++PolePasses;++PoleCase;PoleAttempt=0;PoleNext=true;return;}
    if(T.mode==Scenario::Lift&&T.clean&&T.placed&&!T.first&&++PoleAttempt<Scenario::Attempts){
        PoleNext=true;return;
    }
    ++PoleFaults;PoleFinish();
}
#endif
