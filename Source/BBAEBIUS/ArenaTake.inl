// Offline capture mode for repeatable native play and editorial camera coverage.
// No input files, save imports or external paths. Shipping slates never
// author hits or force results. Development-only rehearsals are marked below.
// Disabled for normal sessions, including interactive & network gameplay.
#include "TakeFrames.inl"
struct FArenaTake {
#if !UE_BUILD_SHIPPING && PLATFORM_WINDOWS
    FTakeFrames Frames;
#endif
    int32 Scene=0,Angle=0,First=1,Last=270,Stride=1,Number=-60,Rate=30,Plan=0;
    FString Directory,Journal;
    TArray<uint8> Track;
    bool HUD=false;
#if !UE_BUILD_SHIPPING
    int32 Drill=0,FlankAt=0;
    // Scene 11, input 19, drills 5..8. Order each blunt form at the smith
    // and repeat the same retreat, plain attacks, drag, handoff and smash.
    bool GripCheck()const{return Scene==11&&Plan==19&&Drill>=5&&Drill<=8;}
    bool PoleCheck()const{return Scene==12&&Plan==19&&Drill>=10&&Drill<=33;}
    // 60..62 put an unshielded sparring partner on a mark. 63..65
    // repeat real Hard encounters with a stationary, attacking or guarding
    // player. Only the marked partner is frozen. No hits are injected.
    // 70/71 use active defenders, 72..75 a stationary sparring partner.
    // The same input and measured collision path is used as normal play.
    bool PatinaCheck()const{return Drill>=70&&Drill<=75;}
    bool PointDrill()const{return Drill>=60&&Drill<=62;}
    bool ExchangeDrill()const{return (Drill>=63&&Drill<=65)||Drill==67||Drill==68;}
    void ObserveGrip(const FPerformer& Actor,const FPerformer& Rival,const Sand::Game& G)const{
        if(PatinaCheck()&&DuelAt){
            const auto& H=G.b.touch(G.b.touchSerial);
            const auto Edge=Actor.Sword?Actor.Sword->GetUpVector():FVector::ZeroVector;
            const double Height=Rival.Shield?Rival.Shield->GetComponentLocation().Z:0.;
            UE_LOG(LogTemp,Display,TEXT("ARENA_WORN f=%d swing=%u wind=%.3f draw=%.2f face=%.3f cam=%.3f blade=%.3f crouch=%.3f guard=%d shield=%.1f escape=%.3f d=%.3f event=%u plate=%d item=%d wear=%.3f bone=%d hp=%.3f block=%d"),
                Number,G.a.swingSerial,G.a.swing,G.a.charging,FMath::Atan2(G.a.face.y,G.a.face.x),G.yaw,
                FMath::Atan2(Edge.Y,Edge.X),G.b.posture.pose.duck,G.b.block?G.b.guardZone:-1,Height,
                G.b.dodge,G.distance(),H.serial,int(H.measured.cover),H.zone,G.b.armorWear(H.zone,H.right),H.measured.bone,G.b.hp,int(H.guarded));
        }
        if(PointDrill()&&DuelAt&&G.a.swing){
            const FVector Axis=Actor.Sword?Actor.Sword->GetUpVector():FVector::ZeroVector;
            const FVector Grip=Actor.Sword?Actor.Sword->GetComponentLocation():FVector::ZeroVector;
            const auto& H=G.b.touch(G.b.touchSerial);
            UE_LOG(LogTemp,Display,TEXT("ARENA_POINT f=%d move=%d pitch=%.3f aim=%.3f left=%.3f z=%.3f grip=%.3f range=%.3f touch=%u zone=%d bone=%d hitZ=%.3f depth=%.3f ax=%.3f ay=%.3f gx=%.3f gy=%.3f"),
                Number,G.a.move,G.elevation,G.a.pointPitch,G.a.swing,Axis.Z,Grip.Z*.01,G.distance(),
                G.b.touchSerial,H.zone,H.measured.bone,H.measured.point.z,H.depth,Axis.X,Axis.Y,Grip.X*.01,Grip.Y*.01);
        }
        if(ExchangeDrill()&&DuelAt){
            const auto& B=G.b;
            if(B.turningCut()&&B.hasShield()&&Rival.Sword&&Rival.Shield&&Rival.GroundShield.Hull.Num()){
                // Measure the finite swept segment, not the ray through
                // the hilt, against the actual board triangles in this pose.
                const auto* Panel=Rival.Shield->GetProcMeshSection(0);
                if(Panel){
                    Sand::FallingBlade::Frame Shape;
                    Sand::FallingBlade::weapon(Shape,B.edgeSchool(),B.weapon!=0,B.fittings.hand==2);
                    const auto& Board=Rival.Shield->GetComponentTransform();
                    const auto& Grip=Rival.Sword->GetComponentTransform();
                    double Room=1.e6;
                    for(int E=0;E<=Shape.extras;++E){
                        const auto Edge=Shape.edge(E);
                        const FVector U=Board.InverseTransformPosition(Grip.TransformPosition(WorldPoint(Edge.a)));
                        const FVector V=Board.InverseTransformPosition(Grip.TransformPosition(WorldPoint(Edge.b)));
                        const auto& Indices=Panel->ProcIndexBuffer;
                        for(int T=0;T+2<Indices.Num();T+=3){
                            FVector P[3];
                            for(int K=0;K<3;++K)P[K]=Panel->ProcVertexBuffer[Indices[T+K]].Position;
                            FVector A,C;
                            double D=0;
                            if(!FMath::SegmentTriangleIntersection(U,V,P[0],P[1],P[2],A,C)){
                                D=FMath::Min(FVector::DistSquared(U,FMath::ClosestPointOnTriangleToPoint(U,P[0],P[1],P[2])),
                                             FVector::DistSquared(V,FMath::ClosestPointOnTriangleToPoint(V,P[0],P[1],P[2])));
                                for(int K=0;K<3;++K){
                                    FMath::SegmentDistToSegmentSafe(U,V,P[K],P[(K+1)%3],A,C);
                                    D=FMath::Min(D,FVector::DistSquared(A,C));
                                }
                            }
                            Room=FMath::Min(Room,FMath::Sqrt(D)-Edge.radius*100.);
                        }
                    }
                    UE_LOG(LogTemp,Display,TEXT("ARENA_RIM f=%d wheel=%d clearance_mm=%.2f"),
                        Number,B.wheel,Room*10.);
                }
            }
            UE_LOG(LogTemp,Display,TEXT("ARENA_EXCHANGE f=%d hard=%d range=%.3f step=%.3f a=%u wind=%.3f b=%u reply=%.3f wheel=%d yaw=%.3f dodge=%.3f block=%d catch=%d damageA=%.2f damageB=%.2f phase=%d draw=%.2f ready=%d read=%d retreat=%.2f stamina=%.1f guard=%.1f cool=%.2f counter=%u parry=%.3f aim=%.2f sidestep=%.3f contact=%d"),
                Number,int(G.hardStory()),G.distance(),B.speed*Sand::dot(B.face,B.stride),G.a.swingSerial,
                G.a.swing,B.swingSerial,B.swing,B.wheel,atan2f(B.face.y,B.face.x),B.dodge,int(B.block),
                G.deflections,G.a.maxHp-G.a.hp,B.maxHp-B.hp,G.phase,G.a.charging,int(B.freeToAct()&&G.sureFooted()),
                int(G.practice.raised),G.practice.retreat-G.roundTime,B.breath,B.guard,B.cool,G.practice.counter,B.parry,
                Sand::dot(G.a.face,B.face),G.a.dodge,G.contacts);
        }
        if(PoleCheck()&&DuelAt&&G.a.swingSerial){
            const auto& B=G.b;
            const auto& H=B.touch(B.touchSerial);
            const FVector Axis=Actor.Sword?Actor.Sword->GetUpVector():FVector::ZeroVector;
            UE_LOG(LogTemp,Display,TEXT("ARENA_POLE f=%d form=%d range=%.3f move=%d cut=%d swing=%.4f serial=%u touch=%u action=%d zone=%d bone=%d speed=%.3f closing=%.3f depth=%.3f damage=%.3f panel=%d brace=%d parry=%d guard=%.3f ax=%.5f ay=%.5f az=%.5f"),
                Number,G.a.fittings.hand,G.distance(),G.a.move,int(G.a.cut),G.a.swing,G.a.swingSerial,
                B.touchSerial,H.action,H.zone,H.measured.bone,H.measured.velocity,H.measured.closing,H.depth,B.maxHp-B.hp,
                int(H.measured.shield),int(B.block),int(H.parried),B.guard,Axis.X,Axis.Y,Axis.Z);
            return;
        }
        if(!GripCheck()||!DuelAt||!Actor.Skin||!Actor.Sword||!Actor.Sword->IsVisible())return;
        const auto& F=G.a;
        const FVector Haft=Actor.Sword->GetUpVector(),Poll=Actor.Sword->GetRightVector();
        const FName Hand=F.leftGrip?TEXT("hand_l"):TEXT("hand_r");
        const auto Socket=Actor.Skin->GetSocketTransform(Hand);
        const FVector Palm=Socket.TransformPosition(WorldPoint(Sand::CourtAct::palm(F.leftGrip)));
        UE_LOG(LogTemp,Display,TEXT("ARENA_GRIP %d %d %d %d %d %d %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f"),
            Number,(Number-DuelAt)*30/Rate,F.fittings.hand,int(F.leftGrip),int(F.cut),F.held,
            F.swing,F.charging,Sand::dot(F.face,G.forward()),Sand::dot(F.stride,G.forward()),
            Haft.X,Haft.Y,Haft.Z,Poll.X,Poll.Y,Poll.Z,
            FVector::Distance(Palm,Actor.Sword->GetComponentLocation()),FVector::DotProduct(Socket.GetUnitAxis(EAxis::X),Haft));
    }
#endif
    FVector Pivot=FVector::ZeroVector;
    bool Cut=true;
    bool Active()const{return Scene>0;}
    void Open(){
        const TCHAR* Cmd=FCommandLine::Get();
        if(GIsEditor||!FParse::Param(Cmd,TEXT("RenderOffscreen"))||!FParse::Param(Cmd,TEXT("unattended")))return;
        int32 Id=0;
        if(!FParse::Value(Cmd,TEXT("ArenaTake="),Id)||Id<1||Id>16)return;
        int32 Slate=0;
        FParse::Value(Cmd,TEXT("ArenaSlate="),Slate);
        FParse::Value(Cmd,TEXT("ArenaLens="),Angle);
        FParse::Value(Cmd,TEXT("ArenaFrom="),First);
        FParse::Value(Cmd,TEXT("ArenaTo="),Last);
        FParse::Value(Cmd,TEXT("ArenaStep="),Stride);
        FParse::Value(Cmd,TEXT("ArenaInput="),Plan);
#if !UE_BUILD_SHIPPING
        FParse::Value(Cmd,TEXT("ArenaGripDrill="),Drill);
#endif
        HUD=FParse::Param(Cmd,TEXT("ArenaHUD"));
        Rate=FParse::Param(Cmd,TEXT("ArenaSixty"))?60:30;
        if(Slate<1||Slate>99999||First<1||Last<First||Last>1800||Last-First>960||
                Stride<1||Stride>90||Angle<0||Angle>39||Plan<0||Plan>23)return;
        Directory=FPaths::ProjectSavedDir()/FString::Printf(TEXT("Dailies/Take%05d"),Slate);
        if(IFileManager::Get().DirectoryExists(*Directory)||!IFileManager::Get().MakeDirectory(*Directory,true)){
            FPlatformMisc::RequestExitWithStatus(false,4);return;
        }
#if !UE_BUILD_SHIPPING && PLATFORM_WINDOWS
        if(!Frames.Listen(Cmd)){FPlatformMisc::RequestExitWithStatus(false,8);return;}
#endif
        Scene=Id;
        FApp::SetFixedDeltaTime(1.0/Rate);FApp::SetUseFixedTimeStep(true);
        Journal=TEXT("frame,time,bout,phase,x1,y1,x2,y2,range,hp1,hp2,on1,on2,hits1,hits2,swing1,swing2,block1,block2,contact,parry,action1,action2,keys,weather,slot,armory,arrival,boss,cut,heroDamage,rivalDamage,blocked,heroClearanceMm,rivalClearanceMm,finish,wait,remain,view,word,span,curtain,ending,leftHand,transfer,reversal,gear,form,missingArm,missingLeg,enemyArm,enemyLeg,breath,edgeClock,swingForce,heroArmour,rivalArmour,touchZone,touchSide,touchDepth,armLossTime,selfZone,selfSide,selfDepth,armL,armR,faceX,faceY,headBeforeMm,headAfterMm\n");
    }
    // Buy the loadout through the normal settlement and order rules. The
    // player receives no more purchases than the preceding rounds allow.
    void Prepare(Sand::Game& G){
        using A=Sand::Armorer;
        constexpr int Levels[]={1,1,6,8,7,12,5,6,11,8,9,17,18,15,14,3};
        constexpr int Skies[]={0,0,0,1,0,0,1,0,0,1,0,0,0,2,0,0};
        constexpr int Tools[]={0,0,0,5,5,5,0,0,0,0,1,5,0,1,1,0};
        constexpr int Forms[]={0,0,1,2,0,1,1,2,0,2,2,2,1,1,0,2};
        const int N=Scene-1;
        G.series=(Scene==7||Scene==8||Scene==10)?Sand::Series::Infinite:Sand::Series::Story;
        G.climate.forced=Skies[N];G.climate.random.seed=86+Scene;
        G.rng.seed=5311u+43u*Plan+unsigned(Scene)*107u;
#if !UE_BUILD_SHIPPING
        if(ExchangeDrill()||PatinaCheck())G.difficulty=Sand::StoryDifficulty::Hard;
#endif
        G.restart();
        for(int I=1;I<Levels[N];++I){
            G.purse.settle(G.boutId,I,G.card.teams());
            const int Order=I==1?A::Cuirass:I==2?A::Shield:I==3?Tools[N]:
                (I%3==1?A::Cuirass:I%3==2&&G.purse.tier(A::Shield)<3?A::Shield:Tools[N]);
            const int Form=
#if !UE_BUILD_SHIPPING
                PoleCheck()&&Order==A::Spear?(Drill-10)%4:
                GripCheck()&&Order==A::Mace?Drill-5:
#endif
                Order==A::Cuirass?(I==1?(Scene%2):Scene==13?2:0):
                Order==A::Shield?(Scene+1)%3:Forms[N];
            if(G.purse.gold>=G.purse.quote(Order,Form))
                G.purse.order(G.boutId,Order,G.purse.tier(Order)+1,G.upgrades,Form);
            G.nextBout();
        }
        Sand::Shop::fitPlayer(G);
#if !UE_BUILD_SHIPPING
        // Use a real unshielded opponent to repeat the same drill with
        // a clear line to the arm. Keep the normal equipment and sweeps.
        if(Drill==71||Drill==80||PointDrill()||(PoleCheck()&&FParse::Param(FCommandLine::Get(),TEXT("ArenaPoleOpen"))))
            G.train(G.b,G.b.rank,Sand::School::Retiarius,G.b.slot);
#endif
    }
    template<class T> bool Begin(T& R){
        ++Number;
        if(Number==1){
            Prepare(R.Duel);
            R.EnterDuel(0);R.Director.Fresh=true;R.Paused=false;
            if(Scene==1)R.Arrival.begin(R.Duel);
#if !UE_BUILD_SHIPPING
            // Rehearse the post-victory sequence without playing the campaign.
            // This slate is for cinematic QA only, never for combat evidence.
            if(Scene==2&&(Drill==66||Drill==76)){
                if(Drill==76)R.Duel.purse.gold=1320;
                // Inspect the shop after a rehearsed win, using ordinary
                // movement, key taps and merchant transactions from here.
                R.Duel.b.finish(Sand::Condition::Incapacitated);
            }
            if(Scene==13&&Drill==50){
                R.Duel.b.finish(Sand::Condition::Incapacitated);
                UE_LOG(LogTemp,Display,TEXT("ARENA_ENDING_REHEARSAL bout=%u"),R.Duel.boutId);
            }
#endif
        }
        if(Number>Last+2){
#if !UE_BUILD_SHIPPING && PLATFORM_WINDOWS
            Frames.Stop();
#endif
            const bool Ok=FFileHelper::SaveArrayToFile(Track,*(Directory/TEXT("sound.s16")))&&
                FFileHelper::SaveStringToFile(Journal,*(Directory/TEXT("frames.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
            FPlatformMisc::RequestExitWithStatus(false,Ok?0:5);
            return false;
        }
        if(Number>=First&&Number<=Last&&((Number-First)%Stride)==0)
            FScreenshotRequest::RequestScreenshot(Directory/FString::Printf(TEXT("f%05d.png"),Number),false,false);
        return true;
    }
    int Buttons(Sand::Game& G,float Dt,bool Shopping){
        using namespace Sand;
        if(Number<1)return 0;
        if(Shopping){
            if(!RoomAt)RoomAt=Number;
            const int F=(Number-RoomAt)*30/Rate;
            if(F<33)return Sand::Forward;
#if !UE_BUILD_SHIPPING
            if(Drill==76)return F==36?Shove:0;
            if(Drill==66){
                if(F==36||F==104||F==147||F==160)return Shove;
                if(F==93)return Two;
                if(F==130)return Four;
                if(F==174)return Three;
                return 0;
            }
#endif
            if(Plan==22||Plan==23){
                // Follow the actual smith with F and a small mouse pan.
                if(F==36)return Shove;
                if(F==134)return Right;
                if(F==160||F==186)return Sand::Forward;
                if(F==269)return Shove;
                return (F>=67&&F<126)||(F>=212&&F<260)?Guard:0;
            }
            if(F==36||F==177)return Shove;
            if(F==75||F==112)return Sand::Forward;
            if(F==142)return Right;
            return 0;
        }
        if(G.phase!=Fight)return 0;
#if !UE_BUILD_SHIPPING
        if(Scene==13&&Drill==50)return 0;
        // 79..82 start with a wounded opponent. The outcome must still come
        // from the player's blade path in the live socket sweep.
        if(Drill>=79&&Drill<=82){
            if(G.roundTime<=0)return 0;
            if(!DuelAt){
                DuelAt=Number;G.a.p={};G.yaw=0;G.drift={};
                G.b.p={Drill==81?1.34f:1.49f,0,0};G.b.hp=Drill==82?G.b.maxHp:7.f;
                G.scriptedOpponent=true;G.b.root=18;G.b.block=false;
                G.b.armorDamage[1]=G.b.armorDamage[2]=G.b.armorDamage[3]=255;
                G.trackEnemy();G.rotateView(0,(Drill==79?.045f:-.077f)-G.elevation);
            }
            const int F=(Number-DuelAt)*30/Rate;
            return F%53>=5&&F%53<25?(Drill==79?Heavy:Light):0;
        }
        if(Drill==83){
            // Back step, landing and a run of light cuts on an open floor.
            if(G.roundTime<=0)return 0;
            if(!DuelAt){
                DuelAt=Number;G.a.p={};G.yaw=0;G.drift={};G.b.p={3.4f,0,0};G.a.face={1,0,0};
                G.scriptedOpponent=true;G.b.root=25;G.b.block=false;
            }
            const int F=(Number-DuelAt)*30/Rate;
            if(F==116){G.a.p={};G.a.face={1,0,0};}
            if(F>=20&&F<100)return Back|(F==24||F==64?Dodge:0);
            return F>=120&&(F-120)%34<8?Light:0;
        }
        if(Drill==77||Drill==78){
            if(G.roundTime<=0)return 0;
            if(!DuelAt){
                DuelAt=Number;G.a.p={};G.yaw=0;G.drift={};G.b.p={4,0,0};G.a.face={1,0,0};
                G.scriptedOpponent=true;G.b.root=25;G.b.block=false;
            }
            if(Drill==78&&Number>DuelAt+Rate*3){
                G.climate.forced=G.climate.sky=Climate::Storm;G.climate.rain=1.f;
            }
            return 0;
        }
        if(PatinaCheck()){
            if(G.roundTime<=0)return 0;
            if(!DuelAt){
                DuelAt=Number;G.a.p={};G.yaw=0;G.drift={};
                G.b.p=Drill>=74?dir(.77f)*1.63f:V{Drill>=72?1.48f:1.94f,0,0};
                G.think=.34f;
                if(Drill>=72){G.scriptedOpponent=true;G.b.root=16;G.b.block=false;}
                G.resetNerve();
            }
            const int F=(Number-DuelAt)*30/Rate;
            if(Drill==72||Drill==73){
                G.trackEnemy();G.rotateView(0,(Drill==72?-.21f:.50f)-G.elevation);
                return F%47>=6&&F%47<25?Heavy:0;
            }
            if(Drill>=74)return F>=6&&F<22?Heavy:0;
            G.trackEnemy();
            int K=G.distance()>1.69f?Sand::Forward:0;
            if(F%56>=4&&F%56<32)K|=Crouch;
            if(F%56>=1&&F%56<21)K|=Light;
            return K;
        }
        if(PointDrill()){
            G.scriptedOpponent=true;
            if(G.roundTime<=0)return 0;
            if(!DuelAt){
                DuelAt=Number;G.a.p={};G.b.p={G.a.intactPole()?2.05f:1.42f,0,0};G.drift={};
                G.b.root=3.f;G.yaw=0;
                G.rotateView(0,(Drill==60?-.21f:Drill==61?.06f:.53f)-G.elevation);
            }
            const int F=(Number-DuelAt)*30/Rate;
            return F>=11&&F<22?(G.a.intactPole()?Light:Heavy):0;
        }
        if(ExchangeDrill()){
            if(G.roundTime<=0)return 0;
            if(!DuelAt)DuelAt=Number;
            G.trackEnemy();
            if(Drill==63)return 0;
            if(Drill==65)return Guard;
            const float Dist=G.distance();
            if(Drill==67){
                // Bait the wide cut. Only step when the opponent's back
                // becomes visible, then close on the recovery with a point.
                if(!FlankAt&&G.b.turningCut()&&dot(G.a.face,G.b.face)>.65f)FlankAt=Number;
                if(!FlankAt)return Guard;
                const int Beat=(Number-FlankAt)*30/Rate;
                if(Beat<4)return Guard;
                if(Beat==4)return Right|Dodge;
                if(Beat<20)return Right|Sand::Forward;
                if(Beat<41)return (Dist>1.46f?Sand::Forward:0)|(Beat<29?Heavy:0);
                return Guard;
            }
            int K=Dist>1.68f?Sand::Forward:0;
            const float Hold=Drill==68?.065f:.63f;
            if(Dist<2.24f&&G.a.freeToAct()&&!G.a.cool&&G.a.charging<Hold)K|=Light;
            return K;
        }
        if(PoleCheck()){
            G.scriptedOpponent=true;
            if(G.roundTime<=0)return 0;
            if(!DuelAt){
                DuelAt=Number;
                // Preset the sparring distance once, then use live controls,
                // wrist poses, forward movement, defence and impact arbitration.
                constexpr float Range[]={1.19f,1.54f,2.36f,1.89f,1.30f,2.24f};
                int32 Cm=0;
                FParse::Value(FCommandLine::Get(),TEXT("ArenaPoleCm="),Cm);
                const float Start=Cm>=100&&Cm<=300?Cm*.01f:Range[(Drill-10)/4];
                G.a.p={0,0,0};G.b.p={Start,0,0};G.drift={};
                G.b.root=2.1f;
            }
            const int F=(Number-DuelAt)*30/Rate;
            if(Drill>=30){
                if(F>=7&&F<26)return Light|(F>=10&&F<23?Sand::Forward:0);
                return 0;
            }
            if(F>=11&&F<22){
                if(FParse::Param(FCommandLine::Get(),TEXT("ArenaPoleTap"))&&Number-DuelAt!=11*Rate/30)return 0;
                return Drill>=26?Heavy:Light;
            }
            return 0;
        }
        if(GripCheck()){
            G.scriptedOpponent=true;
            if(G.roundTime<=0)return 0;
            if(!DuelAt)DuelAt=Number;
            const int F=(Number-DuelAt)*30/Rate;
            if(F<30)return Back;
            if(F<45)return Back|Right;
            if(F>=60&&F<76)return Light;
            if(F>=105&&F<124)return Heavy;
            if((F>=155&&F<170)||(F>=200&&F<216))return Light|Focus;
            if(F==246)return PassGrip;
            if(F>=276&&F<291)return Heavy;
            return 0;
        }
#endif
        const auto& A=G.a;const auto& B=G.b;
        const float D=G.distance();
        const V To=(B.p-A.p).unit();
        const float Turn=atan2f(dot(To,G.forward().right()),dot(To,G.forward()));
        G.rotateView(cap(Turn,-Dt*4.8f,Dt*4.8f),0);
        const bool Pole=A.school==School::Hoplomachus;
        const bool Rush=A.mounted;
        const float Reach=Rush?(B.mounted?2.69f:1.96f):Pole?1.89f:1.34f;
        int K=D>Reach?Sand::Forward:0;
        if(Pole&&!Rush&&D<1.62f&&!A.swing&&!A.held)K=Back;
        // Offline playthroughs use the same button edges and viewport
        // travel as live play. Never assign a limb, weapon state or hit.
        if(Plan>=16){
            if(G.roundTime<=0)return 0;
            if(!DuelAt)DuelAt=Number;
            const int F=(Number-DuelAt)*30/Rate;
#if !UE_BUILD_SHIPPING
            // Development sparring drill. The coach repeats a real, aimed
            // cut. Damage, side, trip, death and continuation remain subject
            // to normal reach, socket sweeps and equipment. No scripted hit.
            if(Drill&&G.phase==Fight&&Scene==11&&(Plan==18||Plan==20)){
                G.scriptedOpponent=true;
                const float Range=Drill==1?1.40f:Drill==2?1.62f:Drill==3?1.83f:1.18f;
                if(F==8)return PassGrip;
                if(G.b.freeToAct()&&!G.b.cool&&D<Range+.07f&&F>44&&!A.rightArmLost&&
                   !A.severed&&G.b.swingSerial<4&&bodyAllows(G.b,Slash)){
                    G.b.target=Arm;G.b.start(Slash,.94f,true);
                    G.b.cut=Plan==18?BladeLine::FromLeft:BladeLine::FromRight;
                }
                if(F<35||A.passing||A.swing)return 0;
                if(Drill>=2&&B.swing>.38f&&B.swing<.88f&&!A.rightArmLost&&
                   (B.swing>(Drill==2?.718f:Drill==3?.61f:.525f)))
                    return Creep|Left;
                const int Walk=D>Range+.10f?Sand::Forward:D<Range-.16f&&B.swing>.38f?Creep|Back:0;
                if((!A.lostArm(false)&&!A.lostArm(true)&&B.swingSerial<4)||A.hitAge<.65f)
                    return Walk;
                if(A.held||(D<1.83f&&A.freeToAct()&&!A.cool))
                    return Focus|(A.charging<.47f?Light:0);
                return Walk;
            }
#endif
            if(Plan==16||Plan==20){
                if(F==18||F==58||(F==101&&Plan==16))return PassGrip;
                if(F<118)return 0;
            }
            if(Plan==18&&F==26)return PassGrip;
            if(A.passing)return 0;
            if(A.swing>0)return (Plan==18||Plan==20||Plan==23)?0:Focus;
            if(!Rush&&D<2.47f&&!A.held&&!A.cool&&B.swing>.38f&&B.swing<.515f&&A.canBlock())return Guard;
            if(Plan==21&&D<3.3f)K|=Crouch;
            const bool ready=F>=(Plan==17||Plan==19?38:118)&&D<2.28f;
            if(A.held||(A.freeToAct()&&A.cool<=.045f&&ready)){
                const bool heavy=Plan==18&&A.weapon;
                K|=Focus;
                if(A.charging<(Plan==21||Plan==22?.83f:Plan==19?.61f:.43f))
                    K|=heavy?Heavy:Light;
            }
            return K;
        }
        const int Cycle=int(A.swingSerial)+Plan;
        if(!Rush&&D<2.85f&&!A.held&&!A.swing&&A.freeToAct()){
            if((B.swing>.38f&&B.swing<.505f&&Plan%4!=1)||(B.swing>.38f&&B.swing<.72f&&Plan%4==3))return Guard;
            if(Plan%5==4&&B.swing>.51f&&B.swing<.59f&&A.breath>=27&&!A.locked)return Dodge|Right;
        }
        if(Plan==6&&!Rush&&D<4.f&&D>2.5f&&A.speed>4.f)K|=Crouch;
        const float Approach=Rush?(B.mounted?4.3f:3.2f):Pole?2.53f:2.12f;
        if(A.held||(A.freeToAct()&&A.cool<=.08f&&D<Approach&&K!=Back)){
            const float Goal=Rush?.14f:Plan%3==1?.22f:Plan%3==2?.78f:.47f;
            const bool Strong=A.weapon?Cycle%2==0:Pole?Cycle%3!=1:Cycle%4==3;
            if(A.charging<Goal)K|=Strong?Heavy:Light;
            K|=Focus;
        }else if(!Rush&&D<Reach+.28f&&A.cool>.18f&&Plan%3==0)K|=Right;
        return K;
    }
    int Keys=0,RoomAt=0,DuelAt=0;
    float InspectTurn()const{
        if((Plan!=22&&Plan!=23)||!RoomAt||!(Keys&Sand::Guard))return 0;
        const float F=(Number-RoomAt)*30.f/Rate;
        const float Delta=30.f/Rate;
        if(F<126)return Delta*(F<81?-.042f:F<120?.031f:0.f);
        return Delta*(F<229?-.029f:F<257?.039f:0.f);
    }
    void Drag(const Sand::Game& G,float& X,float& Y)const{
        X=Y=0;
#if !UE_BUILD_SHIPPING
        if(Drill==74&&G.a.swing>.38f)X=27.f*30/Rate;
#endif
        if(!(Keys&Sand::Focus))return;
#if !UE_BUILD_SHIPPING
        if(GripCheck()){
            const int F=(Number-DuelAt)*30/Rate;
            if(F==155)X=-29;
            if(F==200)Y=-29;
            return;
        }
#endif
        if(Plan>=16){
            const auto& A=G.a;
            if(A.swing>0){
                if(A.swing<.367f&&A.swing>.286f&&!A.riposte){
                    const auto Start=Sand::DirectionInput::startAxis(A.cut);
                    X=Start.x*31.f;Y=Start.y*31.f;
                }
            }else if(Plan==18||Plan==23)Y=-29.f;
            else if(Plan==19){X=23.f;Y=-23.f;}
            else X=Plan==22?29.f:-29.f;
            return;
        }
        const int Part=(Plan+int(G.a.swingSerial))%5;
        if(G.a.weapon&&(Keys&Sand::Heavy)){Y=-26;return;}
        X=Part==0?24:Part==1?-25:Part==2?0:Part==3?-24:22;
        Y=Part==0?-22:Part==1?0:Part==2?-29:Part==3?-22:0;
    }
    // Record the visible weapon after deflection, independently of damage.
    // Millimetres, negative on overlap. 9999 means no eligible board.
    float Clearance[2]={9999,9999};
    static float Gap(FPerformer& A,FPerformer& B,const Sand::Fighter& F,const Sand::Fighter& T){
        if(!F.swing||!F.edgeDriven||F.gear.weaponBroken||!A.Sword||!A.Sword->IsVisible()||
           !FFallingWeapon::ShieldVisible(B,T)||(!T.block&&T.recoil<=0&&!F.intactPole()))return 9999;
        using Tool=Sand::FallingBlade;
        const bool Mace=Sand::BladeMount::mace(A.Equipment,A.Style);
        Tool::Frame Held;
        Tool::weapon(Held,F.edgeSchool(),Mace,F.fittings.hand==2);
        const auto Haft=Tool::haft(F.edgeSchool(),Mace);
        float Best=9999;
        for(int J=0;J<=Held.extras+int(Haft.radius>0);++J){
            const auto Edge=FFallingWeapon::Transform(A.Sword->GetComponentTransform(),J>Held.extras?Haft:Held.edge(J));
            if(Edge.radius<=0)continue;
            for(int I=0;I<9;++I){
                const auto Guard=FFallingWeapon::Transform(B.Shield->GetComponentTransform(),Tool::guard(T.boardSchool(),I));
                Best=FMath::Min(Best,1000.f*(sqrtf(Sand::closest(Edge,Guard).dist2)-Edge.radius-Guard.radius));
            }
        }
        return Best;
    }
    template<class T> void Audio(T& R){
        if(Number<=-60||Number>Last)return;
        int16 Buffer[1024];
        for(int Left=48000/Rate;Left>0;Left-=512){
            const int N=FMath::Min(Left,512);
            if(R.Curtain.active()){
                const int At=FMath::RoundToInt(R.Curtain.time*48000.0)+48000/Rate-Left;
                R.EndingAudio.Render(Buffer,N,At,R.Curtain,R.Paused,R.Muted,R.Track);
            }else{
                R.Mixer.render(Buffer,N,R.Duel.cheer,R.Title,R.Duel.phase,R.Paused,R.Muted);
                R.MixVoices(Buffer,N);
            }
            if(Number>=First)Track.Append(reinterpret_cast<const uint8*>(Buffer),N*4);
        }
        if(Number<First)return;
        auto& G=R.Duel;
        auto Arms=[](const Sand::Fighter& F){return int(F.severed)+2*int(F.rightArmLost);};
        auto Legs=[](const Sand::Fighter& F){return int(F.lostLeg(false))+2*int(F.lostLeg(true));};
        const auto& W=G.b.touch(G.b.touchSerial);
        const auto& Received=G.a.touch(G.a.touchSerial);
        Journal+=FString::Printf(TEXT("%d,%.3f,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.1f,%.1f,%d,%d,%d,%d,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%u,%u,%d,%.2f,%.2f,%d,%.3f,%.3f,%d,%u,%.3f,%d,%d,%d,%.3f,%d,%d,%d,%d,%d,%d,%d,%.2f,%.3f,%.2f,%.2f,%.2f,%d,%d,%.3f,%.3f,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.2f,%.2f\n"),
            Number,G.roundTime,G.level,G.phase,G.a.p.x,G.a.p.y,G.b.p.x,G.b.p.y,G.distance(),
            G.a.hp,G.b.hp,int(G.a.mounted),int(G.b.mounted),G.mount.hits,G.opposing.hits,G.a.swingSerial,G.b.swingSerial,
            int(G.a.block),int(G.b.block),G.contacts,G.deflections,G.a.move,G.b.move,Keys,G.climate.sky,G.b.slot,
            int(R.InArmory()),int(R.Arrival.active()),int(R.Boss.active()),int(G.a.cut),G.hurtHero,G.hurtRival,G.blocks,
            Clearance[0],Clearance[1],R.Closing.owns(G)?int(R.Closing.style):0,G.wait,
            R.Closing.playing(G)?R.Closing.remaining(G.wait):0.f,R.Closing.playing(G)?R.LastView.take:0,
            unsigned(R.Track.voices.caption().id),R.Closing.span,int(R.Curtain.active()),int(G.b.trauma.ending),
            int(G.a.leftGrip),G.a.passPhase,int(G.a.riposte),G.a.weapon,G.a.fittings.hand,
            Arms(G.a),Legs(G.a),Arms(G.b),Legs(G.b),G.a.breath,G.a.swing,G.a.force,
            G.a.armor,G.b.armor,W.zone,int(W.right),W.depth,G.b.hitAge,
            Received.zone,int(Received.right),Received.depth,G.a.injury[Sand::Arm],G.a.rightArmInjury,
            G.a.face.x,G.a.face.y,R.Cadence.headBefore[0],R.Cadence.headAfter[0]);
    }
    // Metres become camera centimetres only here. The director is a spectator:
    // combat continues to use the player's own yaw, evaluated sockets and hits.
    template<class T> void Camera(T& R,FVector& Eye,FVector& Aim,float& Lens,FPostProcessSettings& Post){
        if(!Angle||Number<1||R.Arrival.active()||R.Boss.active()||R.Curtain.active())return;
        auto& G=R.Duel;
        const FVector A=WorldPoint(G.a.p),B=WorldPoint(G.b.p);
        const FVector Side=FVector::RightVector,Front=FVector::ForwardVector,Z=FVector::UpVector;
        const double Tm=double(Number)/Rate;
        const double u=FMath::Clamp(Tm/8.0,0.0,1.0);
        const bool Mounted=G.a.mounted||G.b.mounted;
        const double Height=Mounted?156:103;
        const double Gap=FVector::Dist2D(A,B);
        FVector Subject=(A+B)*.5;
        if(Angle==2||Angle==5||Angle==7||Angle==9||Angle==12||Angle==14)Subject=A;
        if(Angle==3||Angle==6)Subject=B;
        if(Cut){Pivot=Subject;Cut=false;}
        Pivot=FMath::VInterpTo(Pivot,Subject,1.f/Rate,Angle==1?2.1f:Angle==4?9.f:18.f);
        Aim=Pivot+Z*Height;
        switch(Angle){
        case 1:{
            // High travelling establishing shot.
            const double T=.12*Tm-.61;
            const double Range=FMath::Max(1720.0+930*(1-u),.88*Gap);
            Eye=Pivot+(Side*FMath::Cos(T)+Front*FMath::Sin(T))*Range+Z*(1010+730*(1-u));
            Aim+=Z*260;Lens=66-7*float(u);break;}
        case 2:
            Eye=Pivot+Front*(420-110*u)-Side*(196+46*u)+Z*(64+38*u);
            Aim+=Front*62+Z*(Mounted?28:12);Lens=Mounted?61:49;break;
        case 3:
            Eye=Pivot-Front*(423-97*u)+Side*(202+96*u)+Z*(69+64*u);
            Aim-=Front*70;Aim+=Z*19;Lens=Mounted?61:48;break;
        case 4:{
            const double T=.155*Tm-.82;
            const double Range=FMath::Clamp(Gap*.91+210.0,Mounted?656.0:433.0,1900.0);
            Eye=Pivot+(Side*FMath::Cos(T)+Front*FMath::Sin(T))*Range+Z*(Mounted?87:G.card.bridge()?183:64+27*u);
            Lens=57;break;}
        case 5:
            Aim+=Front*126+Z*6;
            Eye=Pivot-Front*116-Side*(Mounted?570:398)+Z*(Mounted?65:44);
            Lens=Mounted?64:57;break;
        case 6:
            Aim+=Z*(Mounted?61:38)-Front*28;
            Eye=Pivot-Front*101-Side*(311-69*u)+Z*(Mounted?168:109);
            Lens=44;break;
        case 7:
            Aim+=Z*(Mounted?80:55);
            Eye=Pivot+Front*(173+45*u)+Side*(91-102*u)+Z*(Mounted?208:134);
            Lens=34;break;
        case 8:
            Aim+=Z*23;
            Eye=Pivot-Front*196-Side*(Mounted?522:387)+Z*(G.card.bridge()?209:191-119*u);
            Lens=59;break;
        case 9:
            Eye=Pivot-Front*180+Side*184+Z*21;
            Aim=Pivot+Front*26+Z*(35+51*u);Lens=44;break;
        case 11:{
            // A crane above the seating. Keep the arena centre fixed while
            // the near parapet passes beneath the camera.
            const double T=Tm*.04-.76;
            const double Distance=4220.-u*900.;
            Eye=(Side*FMath::Cos(T)+Front*FMath::Sin(T))*Distance+Z*(2670.-u*910.);
            Aim=Z*265+Pivot*.12;Lens=76;break;}
        case 12:
            // The lower edge of the shield enters above the tracked gait.
            Eye=Pivot+Front*(65+68*u)-Side*(Mounted?331:206)+Z*15;
            Aim=Pivot+Front*(Mounted?55:17)+Z*(Mounted?68:43);
            Lens=Mounted?47:41;break;
        case 13:{
            const double T=.075*Tm+.08;
            const double Dist=Mounted?483:304;
            Eye=Pivot+(Side*FMath::Cos(T)+Front*FMath::Sin(T))*Dist+Z*(Mounted?178:126);
            Aim=Pivot+Z*(Mounted?202:134);Lens=Mounted?48:45;break;}
        case 14:
            // High over the right shoulder, facing the direction of travel.
            Eye=Pivot-Front*(Mounted?423:268)-Side*(Mounted?137:78)+Z*(Mounted?273:173);
            Aim=Pivot+Front*350+Z*(Mounted?188:129);Lens=Mounted?50:56;break;
        case 16:case 17:case 18:case 19:{
            const FVector Face=WorldPoint(G.a.face).GetSafeNormal2D();
            const FVector Right=Z^Face;
            Aim=A+Face*26.+Z*126.;
            if(Angle==16){Eye=A+Face*240.+Right*(119.-112.*u)+Z*147.;Lens=41;}
            if(Angle==17){Eye=A+Face*44.-Right*338.+Z*114.;Aim+=Face*36.;Lens=54;}
            if(Angle==18){Eye=A-Face*210.-Right*175.+Z*170.;Lens=49;}
            if(Angle==19){Eye=A+Face*95.+Right*355.+Z*118.;Aim+=Face*44.;Lens=56;}
            break;
        }
        case 25:case 26:case 27:case 28:case 29:case 30:case 31:case 32:case 33:
        case 34:case 35:case 36:case 37:case 38:case 39:{
            // Reframe the real performers with a camera-only dolly. No
            // animation samples, props, lighting rigs or hits are replaced.
            const bool Opposite=Angle==26||Angle==30||Angle==33||Angle==37||Angle==39;
            const auto& Actor=Opposite?R.Team.Select(G,R.Rival):R.Hero;
            if(!Actor.Skin)break;
            const auto& F=Opposite?G.b:G.a;
            const auto Skull=Actor.Skin->GetSocketTransform(TEXT("head"));
            const FVector View=Skull.GetUnitAxis(EAxis::X);
            const FVector Across=Skull.GetUnitAxis(EAxis::Y);
            const FVector Up=Skull.GetUnitAxis(EAxis::Z);
            const FVector Focus=Skull.GetLocation()+View*9.+Up*(Actor.Style<0?12.4:5.2);
            const FVector ForwardAxis=WorldPoint(F.face).GetSafeNormal2D();
            const FVector RightAxis=Z^ForwardAxis;
            const double Arc=FMath::Sin(.73*Tm);
            if(Angle>=34){
                const bool IsPoster=Angle==34||Angle==37;
                const bool IsFace=Angle>=38;
                const double Flip=Angle==35||Angle==37?-1.:1.;
                if(IsFace){
                    Aim=Focus-Up*2.2;
                    Eye=Focus+View*67.+Across*(Flip*27.+11.*Arc)+Up*(3.+4.*Arc);
                    Lens=36;
                }else{
                    const FVector Ray=(ForwardAxis+RightAxis*(Flip*.67+.14*Arc)).GetSafeNormal();
                    const FVector FilmRight=(Ray^Z).GetSafeNormal();
                    Aim=Focus-Z*(IsPoster?25.:29.)+FilmRight*(IsPoster?-32.:0.);
                    Eye=Aim+Ray*(IsPoster?176.:148.)-Z*(IsPoster?4.:3.);
                    Lens=IsPoster?54.f:56.f;
                }
            }else if(Angle<=26){
                Aim=Focus+Across*(1.1*Arc);
                Eye=Focus+View*(53.-7.*u)+Across*(27.*Arc)+Up*1.4;
                Lens=22.5f-5.4f*float(u);
            }else if(Angle<=30){
                const double Flip=Angle==28?-1.:1.;
                const bool Wide=Angle==29;
                Aim=Focus-Z*(Wide?41.:25.)+RightAxis*(Wide?-42.:0.);
                Eye=Focus+ForwardAxis*(Wide?235.:147.)+RightAxis*Flip*(63.+29.*Arc)-Z*(Wide?88.:58.);
                Lens=Wide?57.f:46.f;
            }else if(Angle==31){
                Aim=A+Z*(Mounted?176:137);
                Eye=A+ForwardAxis*(457.-125.*u)-RightAxis*(119.+74.*u)+Z*43.;
                Lens=54.f;
            }else{
                const FVector Hand=Actor.Skin->GetSocketLocation(TEXT("hand_r"));
                const FVector Forearm=Actor.Skin->GetSocketLocation(TEXT("lowerarm_r"));
                Aim=(Hand+Forearm)*.5;
                Eye=Aim+ForwardAxis*27.+RightAxis*102.+Z*27.;
                Lens=37.f;
            }
            Post.AutoExposureBias-=.09f;
            Post.VignetteIntensity=.36f;
            break;
        }
        case 20:case 21:case 22:case 23:case 24:{
            const auto& Actor=Angle==21||Angle==23?R.Team.Select(G,R.Rival):R.Hero;
            const auto& Fighter=Angle==21||Angle==23?G.b:G.a;
            const FVector Facing=WorldPoint(Fighter.face).GetSafeNormal2D(),Right=Z^Facing;
            const FVector Head=Actor.Skin?Actor.Skin->GetSocketLocation(TEXT("head")):WorldPoint(Fighter.p)+Z*161.;
            Aim=Head+Facing*8.+Z*4.;
            const bool Near=Angle>=22;
            if(!Near)Aim-=Z*33.;
            Eye=Aim+Facing*(Near?64.:178.)+Right*(Near?23.:25.)+Z*(Near?2.:13.);
            Lens=Near?24.f:56.f;
            if(Angle==24){Aim=Pivot+Z*4;Eye=Pivot+Side*236.+Z*126.;Lens=52.f;}
            break;
        }
        case 15:{
            const double T=.35*Tm-.81;
            const double Dist=FMath::Clamp(Gap*.86+197.0,Mounted?539.:368.,1580.);
            Eye=Pivot+(Side*FMath::Cos(T)-Front*FMath::Sin(T))*Dist+Z*(Mounted?54:28);
            Aim=Pivot+Z*(Mounted?174:112);Lens=58;break;}
        default:
            Eye=Pivot+Z*FMath::Clamp(Gap*1.16+182,520.,2180.)-Side*158+Front*54;
            Lens=61;break;
        }
        Post.bOverride_DepthOfFieldFocalDistance=true;
        Post.bOverride_DepthOfFieldFstop=true;
        Post.DepthOfFieldFstop=Angle==25||Angle==26?5.6f:Angle>=27?3.1f:
            (Angle==7||Angle==6||Angle==12||Angle==13)?3.2f:8.0f;
        Post.DepthOfFieldFocalDistance=float((Aim-Eye).Length());
    }
};
