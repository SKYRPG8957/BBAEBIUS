// Include in FArenaRuntime's development-only diagnostics. The scenario is
// also compiled by Tests/fracture_check.cpp. No assignment to wear, damage,
// break, injury or health. Missing live contact fails the run.
struct FFractureScenario {
    using Gear=Sand::GearStress;
    using Line=Sand::BladeLine;
    // Development-only lab setup. The two equipment cases can be selected
    // independently. Once placed, movement and attacks use live inputs only.
    struct Setup {
        float range=0,yaw=0;
        int hold=0,cut=0;
        bool valid()const{
            return range>=1.08f&&range<=2.65f&&yaw>=-.35f&&yaw<=.35f&&
                   hold>=4&&hold<=36&&cut>=int(Line::High)&&cut<=int(Line::FromLeft);
        }
    };
    Setup setup{};
    struct Parts {
        int count=0,physical=0,visible=0;
        bool original=false,grip=false;
        float low=1.e6f,high=-1.e6f,fast=0,reach=0,bend=0;
    };
    enum Event : unsigned {
        Guarded=1,Loaded=2,Snapped=4,Published=8,Landed=16,Follow=32,
        Deformed=64,BlockedAgain=128,Recovered=256,Unarmed=512,FarAttack=1024,FarMiss=2048
    };
    static constexpr int MaxTicks=1740,MaxAttempts=15,After=392;
    bool sword=false,eyes=false,probeHit=false;
    unsigned probeSwing=0;
    int missAt=0;
    float probeRange=1.82f;
    // After a mace opens the guard the head must travel to the fighter,
    // past the space previously occupied by the board. Change approach and
    // attack line between misses instead of repeating the same empty arc.
    int followTries=0;
    float bodyRange()const{return followTries==0?1.51f:followTries==1?1.31f:1.13f;}
    int age=0,attempts=0,charge=0,button=0,settled=0,errors=0;
    int contactAt=0,breakAt=0,landAt=0,shownAt=0,followAt=0,startAt=0;
    int guardHits=0,firstPass=0,plan=0;
    unsigned round=0,owner=0,enemy=0,previous=0,priorBreak=0,events=0,seen=0;
    float best=0,maxBend=0,peak=0,lowest=1.e6f,top=0,launch=0;
    bool pending=false;
    Gear::Input sample{};
    Gear::Result result{};
    Line line=Line::Free;
    Sand::DirectionInput::Axis mouse{};
    void Begin(Sand::Game& g,bool blade,int seed=2,bool first=false,const Setup* preset=nullptr){
        *this=FFractureScenario{};
        sword=blade;eyes=first;plan=seed>=0&&seed<12?seed:2;
        if(preset){
            if(!preset->valid())++errors;
            else{
                setup=*preset;
                if(plan<6)plan=6;
            }
        }
        g.field=g.playerView=true;
        g.extendedStory=g.requestEntry=g.endless=g.veteran=false;
        g.series=Sand::Series::Classic;g.level=1;g.purse.mace=!sword;
        g.climate.forced=Sand::Climate::Clear;g.round();
        g.firstView=eyes;g.freeLook=false;g.prev=0;g.yaw=g.horseYaw=0;
        g.a.p={-.7f,0};g.a.face={1,0};
        if(setup.valid()){
            g.yaw=g.horseYaw=setup.yaw;
            g.a.face=g.forward();
        }
        g.b.p={-.7f+Range(),0};g.b.face={-1,0};
        g.parked=g.a.p;g.think=g.b.root=95;g.orbit=0;
        if(g.a.weapon!=int(!sword)||g.a.school!=Sand::School::Open||
           g.b.school!=Sand::School::Open||!g.b.canBlock()||g.a.mounted||g.b.mounted)++errors;
        round=g.boutId;owner=1;enemy=2+unsigned(g.b.slot);
    }
    float Range()const{
        if(breakAt)return sword?(missAt?1.054f:probeRange):bodyRange();
        if(setup.valid())return setup.range;
        // When a line finds resistance, repeat it on the same part of the
        // shield. Otherwise vary only stance distance and steering input.
        // Gear1 showed a fast guard 45.7 cm from the hand. Back up to
        // present the outside of the sword. Try a closer, steeper mace arc.
        if(plan>=6){
            constexpr float club[6]={1.715f,1.625f,1.945f,1.745f,1.770f,1.555f};
            constexpr float blade[6]={2.225f,2.145f,2.065f,2.185f,2.075f,2.305f};
            return (sword?blade:club)[plan-6];
        }
        constexpr float stand[6]={1.80f,1.83f,1.72f,1.77f,1.88f,1.80f};
        return stand[plan]+(sword?.1f:0);
    }
    int Keys(Sand::Game& g){
        using namespace Sand;
        ++age;events=0;mouse={};
        if(g.boutId!=round||g.phase!=Fight||!g.a.hp||!g.b.hp)return 0;
        // A stationary sparring partner raises the shield for a wind-up,
        // then rests it between swings. He keeps trying after shield loss.
        // In the blade case he deliberately offers an opening after the snap.
        auto& b=g.b;
        const auto& a=g.a;
        const bool raise=(!sword||!breakAt)&&(charge||a.held||a.swing>.245f);
        b.block=raise&&b.canBlock()&&b.freeToAct();
        if(raise&&!b.broken&&!b.severed&&b.shieldDelay<=0&&!b.canBlock()&&breakAt&&!sword)
            events|=Unarmed;
        const int capture=eyes?0:Focus;
        if(charge){--charge;return capture|button;}
        if(a.held)return capture;
        if(!a.freeToAct()||a.cool||age<52||b.broken||b.stun||b.knock||b.prone())return 0;
        if(breakAt){
            if(setup.valid()&&!followAt&&age-breakAt<114&&fabsf(g.yaw)>.022f)
                return g.yaw>0?TurnLeft:TurnRight;
            if(age-breakAt<114||followAt||age-breakAt>After-36)return 0;
        }else if(attempts==MaxAttempts||age>MaxTicks-88)return 0;
        if(startAt&&age-startAt<81)return 0;
        if(!breakAt&&plan>=6&&b.guard<77.f)return 0;
        // Creep into range with ordinary input. Never move a fighter by
        // assigning positions after the initial placement.
        const float gap=(b.p-a.p).len()-Range();
        if(fabsf(gap)>.022f)return Sand::Creep|(gap>0?Sand::Forward:Sand::Back);
        if(a.speed>.09f)return 0;
        constexpr Line cuts[6]={Line::FromRight,Line::FromLeft,Line::FromRight,
                                Line::LowRight,Line::FromLeft,Line::High};
        button=breakAt&&sword?Heavy:Light;
        if(breakAt){
            line=sword?Line::Point:followTries==0?Line::High:
                followTries==1?Line::FromLeft:Line::LowRight;
            charge=12;
            if(!sword)++followTries;
        }else if(setup.valid()){
            line=Line(setup.cut);charge=setup.hold;
        }else if(plan<6){
            line=cuts[plan];charge=sword?14:22;
        }else{
            constexpr Line club[6]={Line::High,Line::High,Line::FromRight,
                                    Line::FromLeft,Line::High,Line::High};
            constexpr Line blade[6]={Line::FromRight,Line::FromRight,Line::FromRight,
                                     Line::FromLeft,Line::FromLeft,Line::FromRight};
            constexpr int light[6]={10,16,12,11,12,22},edge[6]={14,9,18,16,12,9};
            line=(sword?blade:club)[plan-6];
            charge=(sword?edge:light)[plan-6];
        }
        if(line==Line::LowRight)line=Line::RiseRight;
        if(line==Line::LowLeft)line=Line::RiseLeft;
        mouse=DirectionInput::startAxis(line);
        mouse.x=-mouse.x;mouse.y=-mouse.y;
        startAt=age;
        if(!breakAt)++attempts;
        return capture|button;
    }
    void Watch(const Gear::Input& in,const Gear::Result& out){
        if(!out.accepted)return;
        if(pending||in.bout!=round||in.owner!=owner||in.victim!=enemy||
           !in.shieldId||!in.weaponId||!in.swing||!in.touch.valid()||!in.touch.shield||
           !out.local.valid()||!out.local.shield||!(out.local.closing>0&&out.local.velocity>0)||
           in.weapon!=(sword?Gear::Weapon::Sword:Gear::Weapon::Mace)||
           in.material!=Gear::Material::Wood||in.parry){++errors;return;}
        sample=in;result=out;pending=true;
    }
    static float Incidence(const Gear::Result& r){
        const float speed=r.local.velocity;
        return speed>0?acosf(Sand::cap(r.local.closing/speed))*57.29577951f:0;
    }
    // Called after the active C09a sweep and after all equipment ownership
    // changes for this simulation frame. Validate the measured touch ledger.
    void Read(const Sand::Game& g,const Gear& attack,const Gear& guard,const Parts& view){
        const auto& b=g.b;
        if(round!=g.boutId||attack.bout!=round||guard.bout!=round){++errors;return;}
        const bool fresh=b.touchSerial!=previous;
        const auto& t=b.touch(b.touchSerial);
        if(fresh){
            if(t.serial!=previous+1||!t.measured.valid()||!(t.measured.closing>0)||
               t.guarded!=t.measured.shield||!g.traceMelee)++errors;
            previous=b.touchSerial;
        }
        if(pending){
            pending=false;
            if(!fresh||!t.guarded||t.parried||sample.swing!=g.a.swingSerial||
               attack.weaponId!=sample.weaponId||guard.shieldId!=sample.shieldId||
               fabsf(t.measured.closing-result.local.closing)>.09f)++errors;
            ++guardHits;contactAt=age;events|=Guarded;
            const float dose=sword?result.sideLoad:result.dent;
            peak=fmaxf(peak,dose);
            if(dose>0)events|=Loaded;
            const float current=sword?attack.weaponWear:guard.shieldWear;
            if(current-best>=(sword?.125f:.065f))firstPass=attempts;
            best=fmaxf(best,current);
            if(result.weaponBroke||result.shieldBroke){
                if(breakAt||result.weaponBroke!=sword||result.shieldBroke==sword||
                   attack.weaponBroken!=sword||guard.shieldBroken==sword||current<.9999f)++errors;
                events|=Snapped;breakAt=age;priorBreak=sample.swing;
                probeRange=fmaxf(1.72f,g.distance());
            }
        }else if(fresh&&t.guarded&&!breakAt)++errors;
        if(!breakAt&&!setup.valid()&&startAt&&age-startAt==73&&attempts!=firstPass){
            constexpr int next[12]={1,5,4,2,0,3,7,8,9,10,11,6};
            plan=next[plan];
        }
        if(!breakAt&&view.bend>.20f){
            maxBend=fmaxf(maxBend,view.bend);
            if(!(seen&Deformed))events|=Deformed;
        }
        if(breakAt){
            if((sword&&!attack.weaponBroken)||(!sword&&(!guard.shieldBroken||b.canBlock())))++errors;
            if(!sword&&b.block)events|=BlockedAgain;
            if(sword&&g.a.swingSerial>priorBreak&&!missAt){
                // A real follow-up at the old separation must complete an
                // active C09a swing without touching the opponent. A missing
                // input, idle frame or cancelled wind-up is not a miss.
                if(!probeSwing&&g.a.swing&&g.a.edgeDriven&&g.a.move==Sand::Thrust){
                    probeSwing=g.a.swingSerial;
                    events|=FarAttack;
                }
                if(fresh){probeHit=true;++errors;}
                if(probeSwing&&probeSwing==g.a.swingSerial){
                    if(!g.traceMelee||g.distance()<1.66f||!view.grip||view.reach>51.f)++errors;
                    if(g.a.edgeDriven&&g.a.edgeClosed&&!g.a.swing&&g.a.freeToAct()){
                        missAt=age;
                        if(!probeHit)events|=FarMiss;
                    }
                }
            }
            if(fresh&&age>breakAt&&g.a.swingSerial>(sword?probeSwing:priorBreak)&&
               (!sword||(missAt&&age>missAt&&g.distance()<1.20f))&&!t.guarded&&t.depth>0&&
               t.measured.valid()&&!t.measured.shield&&t.measured.closing>0&&!followAt){
                if(!shownAt||!g.a.edgeDriven||!g.a.edgeClosed||b.hp>=b.maxHp||
                   (sword&&(!view.grip||view.reach>51.f))||(!sword&&!((seen|events)&Unarmed)))++errors;
                followAt=age;events|=Follow;
            }
            if(view.count){
                if(view.count<(sword?1:2)||view.count>(sword?1:3)||view.physical!=view.count||
                   view.visible!=view.count||view.original||!(view.low<=view.high&&view.low>-4.f)||
                   (sword&&(!view.grip||!(view.reach>=45.f&&view.reach<=51.f))))++errors;
                if(!shownAt){shownAt=age;events|=Published;}
                launch=fmaxf(launch,view.fast);
                lowest=fminf(lowest,view.low);top=fmaxf(top,view.high);
                if(view.high<2.5f&&view.low>=-1.1f&&view.fast<10.f){
                    if(++settled==12&&!landAt){landAt=age;events|=Landed;}
                }else settled=0;
            }else if(shownAt)++errors;
            if(followAt&&!g.a.swing&&g.a.freeToAct())events|=Recovered;
        }
        seen|=events;
    }
    bool Complete()const{
        if(breakAt)return age>=breakAt+After||
            (followAt&&age>=followAt+54&&landAt&&settled>=12&&(seen&Recovered));
        return age>=MaxTicks||(attempts==MaxAttempts&&age>=startAt+78);
    }
    bool Passed()const{
        const unsigned required=Guarded|Loaded|Snapped|Published|Landed|Follow|Recovered|
                                (sword?(Deformed|FarAttack|FarMiss):Unarmed);
        return !errors&&!pending&&!(seen&BlockedAgain)&&(seen&required)==required&&
            guardHits>=2&&shownAt>=breakAt&&shownAt-breakAt<=16&&landAt>shownAt&&
            launch>26.f&&top>10.f&&settled>=12;
    }
};
#ifndef BBAEBIUS_FRACTURE_SCENARIO_ONLY
bool FractureCheck=FParse::Param(FCommandLine::Get(),TEXT("ArenaFractureCheck"));
bool FractureFilm=FParse::Param(FCommandLine::Get(),TEXT("ArenaFractureFilm"));
bool FracturePOV=FParse::Param(FCommandLine::Get(),TEXT("ArenaFracturePOV"));
bool FractureFirst=FParse::Param(FCommandLine::Get(),TEXT("ArenaFractureFirstPerson"));
FFractureScenario Fracture;
FString FractureDir,FractureFile,FractureRows,FracturePoses;
int FractureCase=0,FractureFaults=0,FractureShots=0,FractureWrites=0,FracturePlan=2;
int FractureWait=0,FractureStart=0,FracturePeak=0;
bool FractureNext=false,FractureDone=false,FractureSkip=false,FractureTake=false;
FVector FractureEye=FVector::ZeroVector,FractureAim=FVector::ZeroVector;
float FractureLens=56;
TArray<uint8> FracturePCM;
int16 FracturePrevious[1600]{};

void FractureEnd(){
    if(FractureDone)return;
    FractureDone=true;
    if(FractureFilm){
        if(!FracturePeak||FracturePCM.Num()!=FractureShots*6400||
           !FFileHelper::SaveArrayToFile(FracturePCM,*(FractureDir/TEXT("stereo-48000.s16le"))))
            ++FractureFaults;
    }
    if(!FracturePoses.IsEmpty()&&!FFileHelper::SaveStringToFile(FracturePoses,
        *(FractureDir/TEXT("poses.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
        ++FractureFaults;
    if(!FractureShots||FractureShots!=FractureWrites||
       !FFileHelper::SaveStringToFile(FractureRows,*(FractureDir/TEXT("metrics.csv")),
          FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))++FractureFaults;
    UE_LOG(LogTemp,Display,TEXT("ARENA_FRACTURE_END failures=%d frames=%d files=%d peak=%d dir=%s"),
        FractureFaults,FractureShots,FractureWrites,FracturePeak,*FractureDir);
    FPlatformMisc::RequestExitWithStatus(false,FractureFaults?1:0);
}
int FractureKeys(){
    Title=false;Entrance=Intro=0;
    FractureSkip=FractureDone;FractureTake=false;
    if(FractureDone)return 0;
    if(!FractureFile.IsEmpty()){
        if(IFileManager::Get().FileSize(*FractureFile)>128)++FractureWrites;
        else if(FractureNext&&++FractureWait<8){FractureSkip=true;return 0;}
        else{
            ++FractureFaults;
            UE_LOG(LogTemp,Warning,TEXT("ARENA_FRACTURE_MISSING path=%s"),*FractureFile);
        }
        FractureFile.Reset();FractureWait=0;
    }
    if(!CheckFrame){
        FractureDir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/
            TEXT("FractureCheck")/FGuid::NewGuid().ToString());
        FParse::Value(FCommandLine::Get(),TEXT("ArenaFracturePlan="),FracturePlan);
        FractureRows=TEXT("tick,frame,case,stage_tick,event_mask,swing,plan,range_m,guard,hp,")
            TEXT("shield_wear,weapon_wear,normal_mps,speed_mps,incidence_deg,energy_index,rim,side_load,")
            TEXT("lever_m,local_x,local_y,local_z,bend_cm,original,grip_cm,pieces,physical,visible,")
            TEXT("min_floor_gap_cm,max_floor_gap_cm,max_speed_cmps,body_hit,body_zone,body_closing_mps\n");
        UE_LOG(LogTemp,Display,TEXT("ARENA_FRACTURE_BEGIN scripted_inputs=1 forced_break=0 film=%d pov=%d first=%d plan=%d dir=%s"),
            int(FractureFilm),int(FracturePOV),int(FractureFirst),FracturePlan,*FractureDir);
        if(!IFileManager::Get().MakeDirectory(*FractureDir,true)){
            ++FractureFaults;FractureEnd();return 0;
        }
    }
    if(FractureNext){
        FractureNext=false;
        if(++FractureCase==2){FractureEnd();return 0;}
    }
    if(!CheckFrame||FractureCase!=int(Fracture.sword)){
        FFractureScenario::Setup Preset;
        const bool SwordCase=FractureCase==1;
        const TCHAR* Cmd=FCommandLine::Get();
        const bool HasRange=FParse::Value(Cmd,SwordCase?TEXT("ArenaSwordRange="):TEXT("ArenaMaceRange="),Preset.range);
        const bool HasYaw=FParse::Value(Cmd,SwordCase?TEXT("ArenaSwordYaw="):TEXT("ArenaMaceYaw="),Preset.yaw);
        const bool HasHold=FParse::Value(Cmd,SwordCase?TEXT("ArenaSwordHold="):TEXT("ArenaMaceHold="),Preset.hold);
        const bool HasLine=FParse::Value(Cmd,SwordCase?TEXT("ArenaSwordLine="):TEXT("ArenaMaceLine="),Preset.cut);
        const bool Custom=HasRange||HasYaw||HasHold||HasLine;
        Fracture.Begin(Duel,SwordCase,FracturePlan,FractureFirst,Custom?&Preset:nullptr);
        if(Custom){
            UE_LOG(LogTemp,Display,TEXT("ARENA_FRACTURE_INPUT case=%d valid=%d range_m=%.4f yaw_rad=%.4f hold=%d line=%d"),
                FractureCase,int(Preset.valid()),Preset.range,Preset.yaw,Preset.hold,Preset.cut);
        }
        Director.First=FractureFirst;Director.Fresh=true;
        FractureStart=FractureShots;
    }
    ++CheckFrame;
    return Fracture.Keys(Duel);
}
void FractureMouse(float& X,float& Y){
    Duel.freeLook=false;Duel.firstView=Director.First=FractureFirst;
    X=Fracture.mouse.x*34.f;Y=Fracture.mouse.y*34.f;
}
// Sample the actual published components. Collision hull bounds can hide a
// visibly buried rim. FShieldBody::Lowest measures the rendered vertices.
FFractureScenario::Parts FractureParts(FPerformer& Opponent,FVector& Center){
    FFractureScenario::Parts V;
    Center=FVector::ZeroVector;
    const bool Sword=Fracture.sword;
    auto* Original=Sword?Hero.Sword:Opponent.Shield;
    if(!Original)return V;
    const auto* Face=Original->GetProcMeshSection(0);
    V.original=Original->IsVisible()&&Face&&Face->bSectionVisible;
    V.bend=Sword?Hero.WeaponView.BendCm():0.f;
    const double Floor=100.*(Sword?Duel.a.p.z:Duel.b.p.z);
    auto Measure=[&](UProceduralMeshComponent* Part){
        if(!Part)return;
        ++V.count;
        Center+=Part->GetComponentLocation();
        const auto* Surface=Part->GetProcMeshSection(0);
        if(Part->IsVisible()&&Surface&&Surface->bSectionVisible&&Surface->ProcIndexBuffer.Num()>=3)
            ++V.visible;
        if(Part->IsSimulatingPhysics()&&Part->GetCollisionResponseToChannel(ECC_WorldStatic)==ECR_Block){
            ++V.physical;
            V.fast=FMath::Max(V.fast,float(Part->GetPhysicsLinearVelocity().Size()));
        }
        const float Lowest=float(FShieldBody::Lowest(Part)-Floor);
        V.low=FMath::Min(V.low,Lowest);V.high=FMath::Max(V.high,Lowest);
    };
    if(Sword){
        auto* Grip=Hero.WeaponView.GripPart();
        if(Grip&&Grip->IsVisible()&&Grip->GetAttachParent()==Original&&!Grip->IsSimulatingPhysics()){
            const auto* Section=Grip->GetProcMeshSection(0);
            if(Section&&Section->bSectionVisible){
                V.grip=true;
                const auto& Local=Original->GetComponentTransform();
                const auto& Held=Grip->GetComponentTransform();
                for(const auto& P:Section->ProcVertexBuffer){
                    const auto World=Held.TransformPosition(P.Position);
                    V.reach=FMath::Max(V.reach,float(Local.InverseTransformPosition(World).Z));
                }
            }
        }
        Measure(Hero.WeaponView.TipPart());
    }else{
        FLooseGuards Free;
        Opponent.ShieldView.Collect(Free);
        for(int I=0;I<Free.Count;++I)Measure(Free.Pieces[I]);
        if(Free.Count!=Opponent.ShieldView.Count())++Fracture.errors;
    }
    if(V.count)Center/=double(V.count);
    return V;
}
// Capture only measured actor frames around active swings. This table is
// for reproducing missed approaches off-line. It never feeds the verdict.
void RecordFracturePose(FPerformer& Opponent){
    const auto& A=Duel.a;
    if(Fracture.plan<6||Fracture.breakAt||!A.edgeDriven||!A.swing||A.swing>.54f||A.swing<.23f||
       !Hero.Sword||!Hero.Skin||!Opponent.Shield||!Hero.Pose)return;
    const auto M=Sand::BladeMount::motion(A,Hero.Style,Hero.Pose->Cue);
    const auto P=FFallingWeapon::Attachment(Hero.Sword);
    const auto S=FFallingWeapon::Attachment(Opponent.Shield);
    const auto H=FFallingWeapon::Point(Hero.Skin->GetSocketLocation(TEXT("hand_r")));
    if(FracturePoses.IsEmpty()){
        FracturePoses=TEXT("tick,case,swing,plan,remaining,wind,force,guard,closed,line,lead,follow,range,")
            TEXT("ax,ay,az,bx,by,bz,hx,hy,hz,px,py,pz,xx,xy,xz,yx,yy,yz,zx,zy,zz,")
            TEXT("ox,oy,oz,ux,uy,uz,vx,vy,vz,wx,wy,wz\n");
    }
    FracturePoses+=FString::Printf(TEXT("%d,%d,%u,%d,%.6f,%.6f,%.6f,%d,%d,%d,%.6f,%.6f,%.6f"),
        CheckFrame,FractureCase,A.swingSerial,Fracture.plan,A.swing,A.wind,A.force,
        int(Duel.b.block),int(A.edgeClosed),int(M.line),M.lead,M.follow,Duel.distance());
    for(auto B:{A.p,Duel.b.p,H,P.origin,P.x,P.y,P.z,S.origin,S.x,S.y,S.z})
        FracturePoses+=FString::Printf(TEXT(",%.6f,%.6f,%.6f"),B.x,B.y,B.z);
    FracturePoses+=TEXT("\n");
}
void FractureView(FPerformer& Opponent,FVector& Eye,FVector& Aim,float& Lens,FPostProcessSettings& Post){
    if(!FractureCheck||FractureDone||FractureSkip)return;
    using S=FFractureScenario;
    auto& R=Fracture;
    FVector Center;
    const auto V=FractureParts(Opponent,Center);
    if(R.age==44&&(!Hero.Sword||!Opponent.Shield||!Opponent.Shield->IsVisible()||
       Sand::BladeMount::mace(Hero.Equipment,Hero.Style)==R.sword||
       !Duel.a.gear.weaponId||!Duel.b.gear.shieldId||Duel.b.gear.shieldBroken||Duel.a.gear.weaponBroken||
       Duel.a.gear.weaponWear||Duel.b.gear.shieldWear||V.count||V.grip||V.bend>.01f))++R.errors;
    RecordFracturePose(Opponent);
    R.Read(Duel,Duel.a.gear,Duel.b.gear,V);
    const int Since=R.breakAt?R.age-R.breakAt:-1;
    const bool Flying=V.count&&Since>=0&&Since<91;
    if(!FracturePOV&&!FractureFirst){
        const FVector Mid=(WorldPoint(Duel.a.p)+WorldPoint(Duel.b.p))*.5;
        FVector FocusPoint=Mid+FVector(0,0,120);
        FVector Offset(-65.,323.,53.);
        float Fov=53.f;
        if(Flying){
            FocusPoint=Center+FVector(0,0,12);
            Offset=FVector(-82,254,81);
            Fov=57.f;
        }else if(!R.breakAt&&R.sword&&V.bend>.2f&&Hero.Sword&&!Duel.a.swing){
            const auto& Weapon=Hero.Sword->GetComponentTransform();
            FocusPoint=Weapon.TransformPosition(FVector(0,0,58));
            Offset=FVector(-28,214,59);Fov=47.f;
        }else if(!R.breakAt&&Opponent.Shield){
            FocusPoint=FMath::Lerp(FocusPoint,Opponent.Shield->GetComponentLocation(),.61);
            Offset=FVector(-117,248,28);Fov=48.f;
        }
        const double Ease=R.age==1?1.:Flying?.24:.12;
        FractureAim=FMath::Lerp(FractureAim,FocusPoint,Ease);
        FractureEye=FMath::Lerp(FractureEye,FocusPoint+Offset,Ease);
        FractureLens=FMath::Lerp(FractureLens,Fov,float(Ease));
        Eye=FractureEye;Aim=FractureAim;Lens=FractureLens;
        Post.DepthOfFieldFstop=12.f;
        Post.DepthOfFieldFocalDistance=float((Eye-Aim).Size());
    }
    if(R.events&S::Guarded){
        UE_LOG(LogTemp,Display,TEXT("ARENA_FRACTURE_CONTACT tick=%d case=%d swing=%u normal_mps=%.3f incidence_deg=%.2f energy_index=%.3f rim=%.3f side=%.3f shield=%.4f weapon=%.4f"),
            CheckFrame,FractureCase,R.sample.swing,R.result.local.closing,S::Incidence(R.result),
            R.result.energy,R.result.rim,R.result.sideLoad,Duel.b.gear.shieldWear,Duel.a.gear.weaponWear);
    }
    const bool Marker=(R.events&(S::Guarded|S::Snapped|S::Published|S::Landed|S::Follow|S::Deformed|S::FarAttack|S::FarMiss))!=0;
    const bool Still=Marker||R.age==44||Since==9||Since==24||Since==49||Since==87||
        (R.followAt&&R.age==R.followAt+14)||(R.contactAt&&R.age==R.contactAt+9)||
        (R.startAt&&R.age==R.startAt+30);
    // The optional 30 fps cut keeps full attack windows and post-break
    // motion, removing long idle gaps. 'tick' retains the unedited clock.
    const bool Sequence=R.age>=32&&(!R.startAt||R.age-R.startAt<=68||R.breakAt);
    FractureTake=FractureFilm?((CheckFrame&1)==0&&Sequence):Still;
    int Frame=-1;
    if(FractureTake){
        if(FScreenshotRequest::IsScreenshotRequested()){
            ++FractureFaults;FractureTake=false;
        }else{
            // Refuse to fill a nearly full laptop with PNGs. No old files
            // are modified or removed, even after a failed capture.
            if(FractureShots%15==0){
                uint64 Total=0,Free=0;
                if(!FPlatformMisc::GetDiskTotalAndFreeSpace(FractureDir,Total,Free)||
                   Free<2ull*1024*1024*1024){
                    UE_LOG(LogTemp,Warning,TEXT("ARENA_FRACTURE disk check failed or under 2 GiB free"));
                    ++FractureFaults;FractureEnd();return;
                }
            }
            Frame=FractureShots++;
            FractureFile=FractureDir/FString::Printf(TEXT("%05d.png"),Frame);
            FScreenshotRequest::RequestScreenshot(FractureFile,false,false);
        }
    }
    const bool Guarded=(R.events&S::Guarded)!=0;
    const auto& C=R.result.local;
    const auto& T=Duel.b.touch(Duel.b.touchSerial);
    const bool Body=(R.events&S::Follow)!=0;
    FractureRows+=FString::Printf(TEXT("%d,%d,%d,%d,%u,%u,%d,%.4f,%.3f,%.3f,%.5f,%.5f,")
        TEXT("%.4f,%.4f,%.3f,%.4f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,")
        TEXT("%.4f,%d,%.4f,%d,%d,%d,%.4f,%.4f,%.3f,%d,%d,%.4f\n"),
        CheckFrame,Frame,FractureCase,R.age,R.events,Duel.a.swingSerial,R.plan,Duel.distance(),
        Duel.b.guard,Duel.b.hp,Duel.b.gear.shieldWear,Duel.a.gear.weaponWear,
        Guarded?C.closing:0.f,Guarded?C.velocity:0.f,Guarded?S::Incidence(R.result):0.f,
        Guarded?R.result.energy:0.f,Guarded?R.result.rim:0.f,Guarded?R.result.sideLoad:0.f,
        Guarded?R.result.lever:0.f,Guarded?C.point.x:0.f,Guarded?C.point.y:0.f,Guarded?C.point.z:0.f,
        V.bend,int(V.original),V.reach,V.count,V.physical,V.visible,
        V.count?V.low:0.f,V.count?V.high:0.f,V.fast,int(Body),Body?T.zone:-1,Body?T.measured.closing:0.f);
    if(!R.Complete()&&Duel.phase==Sand::Fight&&Duel.a.hp>0&&Duel.b.hp>0)return;
    const bool Pass=R.Passed()&&FractureShots-FractureStart>=6;
    if(!Pass)++FractureFaults;
    UE_LOG(LogTemp,Display,TEXT("ARENA_FRACTURE_CASE case=%d passed=%d errors=%d attempts=%d guards=%d mask=%u break=%d published=%d landed=%d miss=%d follow=%d max_wear=%.4f bend_cm=%.2f floor_cm=%.2f speed_cmps=%.2f"),
        FractureCase,int(Pass),R.errors,R.attempts,R.guardHits,R.seen,R.breakAt,R.shownAt,
        R.landAt,R.missAt,R.followAt,R.best,R.maxBend,R.shownAt?R.lowest:0.f,R.launch);
    FractureNext=true;
}
void FractureMix(){
    if(!FractureFilm||FractureDone||FractureSkip||!CheckFrame)return;
    int16 Stereo[1600];
    for(int Start=0;Start<800;Start+=400){
        auto* P=Stereo+2*Start;
        Mixer.render(P,400,Duel.cheer,Title,Duel.phase,Paused,Muted);
        MixVoices(P,400);
    }
    if(CheckFrame&1){
        FMemory::Memcpy(FracturePrevious,Stereo,sizeof(Stereo));
    }else if(FractureTake){
        for(int I=0;I<1600;++I){
            FracturePeak=FMath::Max(FracturePeak,FMath::Abs(int(FracturePrevious[I])));
            FracturePeak=FMath::Max(FracturePeak,FMath::Abs(int(Stereo[I])));
        }
        FracturePCM.Append(reinterpret_cast<const uint8*>(FracturePrevious),3200);
        FracturePCM.Append(reinterpret_cast<const uint8*>(Stereo),3200);
    }
}
#endif
