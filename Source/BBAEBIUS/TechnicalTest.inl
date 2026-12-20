// This fixture also runs in the standalone regression. It stages only the
// starting positions, ordinary button presses and enemy windups.
struct FRideScenario {
    static constexpr int Last=840, SamplesPerTick=48000/60;
    static int Picture(int N){return N>0&&N<=Last&&N%2==1?N/2:-1;}
    static bool Still(int N){
        for(int Shot:{41,57,84,160,184,193,199,207,218,230,266,328,338,437,521,528,
                      534,541,551,568,602,649,680,707,744,771,784,823,832})
            if(N==Shot)return true;
        return false;
    }
    static int Segment(int N){return N<121?1:N<283?2:N<721?3:4;}
    // The film keeps an exact 30 Hz cadence. Key poses falling between
    // movie frames stay separate, never replacing or duplicating a frame.
    static bool Extra(int N){return Still(N)&&Picture(N)<0;}
    static float EjectPan(int N){
        if(N<521||N>=721)return 0;
        const float T=Sand::cap((N-521)/32.f);
        return T*T*(3-2*T);
    }
    static const Sand::Fighter& subject(const Sand::Game& G,int N){
        return N>=721?G.lanes[0].rival:G.b;
    }
    static bool Start(int N){return N==1||N==121||N==283||N==721;}
    static int Keys(Sand::Game& G,int N){
        using namespace Sand;
        if(Start(N)){
            G.field=G.playerView=true;G.extendedStory=false;
            G.series=N==721?Series::Story:Series::Classic;
            G.level=N==721?7:4;G.climate.forced=Climate::Clear;
            G.round();G.prev=0;G.yaw=G.horseYaw=0;
            G.a.p={N==1?-4.f:N==121?-13.f:0.f,0};G.a.face={1,0};G.parked=G.a.p;
            G.b.p={N==721?9.f:N==283?1.94f:0.f,0};G.b.face={-1,0};
            G.think=G.b.root=95;
            if(N==721){
                for(auto& Pair:G.lanes){
                    Pair.ally.root=Pair.rival.root=95;
                    Pair.allyThink=Pair.rivalThink=95;
                }
                G.lanes[0].rival.p={2.13f,.17f};
            }
        }
        if(N>=16&&N<=76)return Sand::Forward|Sand::Creep;
        if(N>=135&&N<=194)return Sand::Forward;
        if(N==295||N==393||N==491||N==642){
            G.b.target=Chest;G.b.start(Thrust,.48f,true);
        }
        if(N==618||N==636)return Sand::Ride;
        if(N>=748&&N<=758)return Sand::Light;
        if(N==790){
            auto& Extra=G.lanes[0].rival;
            Extra.target=Chest;Extra.start(Thrust,.47f,true);
        }
        return 0;
    }
};
#ifndef BBAEBIUS_RIDE_SCENARIO_ONLY
// Development-only repeatable shots in the actual playing field. The fixture
// fixes initial positions and the wind-up, never the outcome or crowd response.
bool Survey=FParse::Param(FCommandLine::Get(),TEXT("ArenaSurvey"));
bool Pebbles=FParse::Param(FCommandLine::Get(),TEXT("ArenaPebbles"));
bool RideFilm=FParse::Param(FCommandLine::Get(),TEXT("ArenaRideFilm"));
bool RideCheck=RideFilm||FParse::Param(FCommandLine::Get(),TEXT("ArenaRideCheck"));
bool Technical=RideCheck||Survey||Pebbles||FParse::Param(FCommandLine::Get(),TEXT("ArenaTechnicalTest"));
bool Film=RideFilm||FParse::Param(FCommandLine::Get(),TEXT("ArenaTechFilm"));
struct FTrial {
    float Bend=0,Other=0,Lean=0,Recovered=0,Speed=0,Drop=1000;
    int Poses=0,Failed=0,Loose=-1,Miss=-1;
    int Simulated=0;
    bool Fell=false;
    FVector Origin=FVector::ZeroVector;
    int KickFrame=0;
    FVector Rock=FVector::ZeroVector;
    // The fixture uses the same two completed right toe samples as Sweep.
    // Pick a low, advancing step over the clear centre strip. Plant once,
    // outside the previous toe, with the outer edge in the next toe path.
    static constexpr float TestRadius=.055f;
    static bool KickSite(Sand::V From,Sand::V To,Sand::V& Site){
        const auto Delta=To-From;
        if(To.x<-.8f||To.x>.8f||To.y<.04f||To.y>.29f||To.z<TestRadius||To.z>.122f)return false;
        if(Delta.x<.08f||Delta.len()>.35f||Delta.z>.003f||fabsf(Delta.y)>.03f)return false;
        Site={To.x+.035f,To.y+.04f,0};
        return true;
    }
    void Expect(bool Ok,const TCHAR* Name){
        if(!Ok)++Failed;
        UE_LOG(LogTemp,Display,TEXT("TECH_CHECK %s pass=%d"),Name,int(Ok));
    }
} Trial;
static constexpr int LastTrial=1950;
// The kneeling take hands off to Chaos around tick 1381. Keep the fall
// on screen through the first ground contact before staging the sandal.
static constexpr int SoleStart=1431,PlantStone=SoleStart+24;


// Run the unmodified Game::tick and real character updates at 60 Hz. Keep
// frame capture opt-in and local to this development run.
bool RidePOV=FParse::Param(FCommandLine::Get(),TEXT("ArenaRidePOV"));
FString RideDir;
float RidePeakCm=0,RideSpeed=0;
int RideCaptured=0;
bool RideDetail=FParse::Param(FCommandLine::Get(),TEXT("ArenaRideDetail"));
int RideExtras=0,RidePeakPCM=0;
FString RideMarkers;
void RideMix(){
    if(CheckFrame<1||CheckFrame>FRideScenario::Last)return;
    // Match the production stereo path even on -nosound. One mixer tick
    // always occupies 800 sample frames, independent of GPU readback time.
    int16 ProbePCM[1024];
    for(int Remain=FRideScenario::SamplesPerTick;Remain>0;Remain-=512){
        const int N=FMath::Min(Remain,512);
        Mixer.render(ProbePCM,N,Duel.cheer,Title,Duel.phase,Paused,Muted);
        MixVoices(ProbePCM,N);
        for(int I=0;I<N*2;++I)RidePeakPCM=FMath::Max(RidePeakPCM,FMath::Abs(int(ProbePCM[I])));
        ProofAudio.Append(reinterpret_cast<const uint8*>(ProbePCM),4*N);
    }
}
void RideView(const FPerformer& Opponent,FVector& Eye,FVector& Aim,float& Lens,FPostProcessSettings& Post){
    const int N=CheckFrame;
    const auto& G=Duel;
    const auto& A=G.a;
    const auto& B=G.b;
    const auto& Target=FRideScenario::subject(G,N);
    const FVector P=WorldPoint(A.p),Q=WorldPoint(Target.p);
    if(N==1){
        RideDir=FPaths::ProjectSavedDir()/TEXT("RideCheck")/FGuid::NewGuid().ToString();
        Trial.Expect(IFileManager::Get().MakeDirectory(*RideDir,true),TEXT("ride_directory"));
        if(RideFilm){
            ProofAudio.Reset(FRideScenario::Last*FRideScenario::SamplesPerTick*4);
            RideMarkers=TEXT("tick,segment,reset,video_index,key_pose,extra_png,audio_sample,speed_mm_s,hero_hp100,foe_hp100,horse_hits,mounted,saddle_mm,lift_mm,gap_mm,hero_fall,foe_fall,swing_serial,swing_ms,sounds\n");
        }
        UE_LOG(LogTemp,Display,TEXT("ARENA_RIDE_BEGIN dir=%s film=%d pov=%d detail=%d stereo=%d"),
               *RideDir,int(Film),int(RidePOV),int(RideDetail),int(RideFilm));
    }
    if(!RidePOV){
        // A near-profile view retains the hooves, rider and point of impact.
        // Keep both silhouettes inside the gate during the approach.
        const double Pull=FMath::Max(0.,(Q-P).Size()-340.);
        const FVector Centre=(P+Q)*.5;
        const double Pan=FRideScenario::EjectPan(N);
        Aim=Centre+FVector(0,0,125.-32.*Pan);
        Eye=Centre+FVector(-131.,570.+Pull,155.+Pull*.11);
        Lens=58.f;
        if(RideDetail&&N>=283){
            // An oblique second take separates hands, shield rim and horse.
            // Keep the same angle for each segment, including the impact.
            Aim=Centre+FVector(46.,0,154.-82.*Pan);
            Eye=Centre+FVector(226.,367.,243.-66.*Pan);
            Lens=47.f;
        }
        Post.DepthOfFieldFocalDistance=(Eye-Aim).Length();
        Post.DepthOfFieldFstop=11.f;
    }
    if(N<283)RideSpeed=FMath::Max(RideSpeed,A.speed);
    if(N==112){
        Trial.Expect(Steed.Horse&&Steed.Horse->IsVisible()&&Hero.Saddle>50,TEXT("ride_seated"));
        Trial.Expect(RideSpeed>3&&RideSpeed<4&&!G.hurtRival&&!B.trauma.sequence,TEXT("ride_walk_contact"));
        RideSpeed=0;
    }
    if(N>=121&&N<283&&Opponent.Skin)
        RidePeakCm=FMath::Max(RidePeakCm,float(Opponent.Skin->GetComponentLocation().Z-Q.Z));
    if(N==276){
        Trial.Expect(RideSpeed>14&&G.hurtRival==1&&B.trauma.sequence==1,TEXT("ride_one_charge"));
        Trial.Expect(RidePeakCm>22&&RidePeakCm<70&&B.p.len()>1.55f,TEXT("ride_visible_launch"));
    }
    if(N==369||N==454)
        Trial.Expect(A.mounted&&A.hp==A.maxHp&&!G.hurtHero&&G.mount.hits==(N==369?1:2),TEXT("ride_mount_absorbs"));
    if(N==553)
        Trial.Expect(!A.mounted&&G.mount.fled&&G.mount.hits==3&&!G.hurtHero&&A.hp==A.maxHp&&
                     A.trauma.sequence==1&&Hero.Saddle<2,TEXT("ride_third_ejects"));
    if(N==639)
        Trial.Expect(A.freeToAct()&&!A.mounted&&!G.horseUnlocked()&&Steed.Horse&&Steed.Horse->IsVisible()&&
                     (G.parked-A.p).len()>8,TEXT("ride_flees_once"));
    if(N==709)
        Trial.Expect(G.hurtHero==1&&A.hp<A.maxHp&&G.mount.hits==3,TEXT("ride_on_foot_damage"));
    if(N==836)
        Trial.Expect(!G.focused&&B.slot==0&&B.hp==B.maxHp&&Target.hp<Target.maxHp&&
                     G.mount.hits==1&&A.hp==A.maxHp,TEXT("ride_unlocked_lane"));
    if(FRideScenario::Still(N)){
        UE_LOG(LogTemp,Display,TEXT("ARENA_RIDE frame=%d speed=%.2f hero=%.2f rival=%.2f horse_hits=%d mounted=%d saddle_cm=%.2f lift_cm=%.2f gap_m=%.2f"),
            N,G.horseSpeed(),A.hp,Target.hp,G.mount.hits,int(A.mounted),Hero.Saddle,100.f*Target.launchHeight(),A.mounted?0.f:(G.parked-A.p).len());
        if(!Film){
            FScreenshotRequest::RequestScreenshot(RideDir/FString::Printf(TEXT("Ride%04d.png"),N),false,false);
            ++RideCaptured;
        }
    }
    if(Film&&N<=FRideScenario::Last){
        const int Index=FRideScenario::Picture(N);
        if(Index>=0){
            FScreenshotRequest::RequestScreenshot(RideDir/FString::Printf(TEXT("%05d.png"),Index),false,false);
            ++RideCaptured;
        }
        if(RideFilm){
            if(FRideScenario::Extra(N)){
                FScreenshotRequest::RequestScreenshot(RideDir/FString::Printf(TEXT("Ride%04d.png"),N),false,false);
                ++RideExtras;
            }
            RideMarkers.Appendf(TEXT("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%u,%d,%u\n"),
                N,FRideScenario::Segment(N),int(FRideScenario::Start(N)),Index,int(FRideScenario::Still(N)),
                int(FRideScenario::Extra(N)),(N-1)*FRideScenario::SamplesPerTick,FMath::RoundToInt(1000.f*G.horseSpeed()),
                FMath::RoundToInt(100.f*A.hp),FMath::RoundToInt(100.f*Target.hp),G.mount.hits,int(A.mounted),
                FMath::RoundToInt(10.f*Hero.Saddle),FMath::RoundToInt(1000.f*Target.launchHeight()),
                FMath::RoundToInt(1000.f*(Target.p-A.p).len()),A.trauma.sequence,Target.trauma.sequence,
                A.swingSerial,FMath::RoundToInt(1000.f*A.swing),unsigned(G.sounds));
            return;
        }
        Recorded.atmosphere(Spectators.waveBoo,Spectators.waveCheer,G.climate.rain,G.climate.thunder,G.audibleHorse());
        Recorded.gravel(Gravel.Loud,Gravel.Rumble);
        Recorded.trigger(G.sounds,G.impact,Transition);
        int16 Samples[400];
        Recorded.render(Samples,400,G.cheer,false,G.phase,false,false);
        Soundtrack.Append(reinterpret_cast<uint8*>(Samples),sizeof(Samples));
        if(N==FRideScenario::Last)
            Trial.Expect(FFileHelper::SaveArrayToFile(Soundtrack,*(RideDir/TEXT("Soundtrack.pcm"))),TEXT("ride_audio"));
    }
    if(N==FRideScenario::Last+6){
        int Present=0,ExtraPresent=0;
        for(int I=1;I<=FRideScenario::Last;++I){
            const int Index=FRideScenario::Picture(I);
            if(RideFilm&&FRideScenario::Extra(I)&&
               IFileManager::Get().FileSize(*(RideDir/FString::Printf(TEXT("Ride%04d.png"),I)))>0)++ExtraPresent;
            if(Film?(Index<0):!FRideScenario::Still(I))continue;
            const FString File=Film?FString::Printf(TEXT("%05d.png"),Index):FString::Printf(TEXT("Ride%04d.png"),I);
            if(IFileManager::Get().FileSize(*(RideDir/File))>0)++Present;
        }
        Trial.Expect(Present==(Film?FRideScenario::Last/2:29)&&Present==RideCaptured,TEXT("ride_frames"));
        if(RideFilm){
            Trial.Expect(ExtraPresent==RideExtras,TEXT("ride_key_poses"));
            Trial.Expect(FFileHelper::SaveStringToFile(RideMarkers,*(RideDir/TEXT("RideMarkers.csv")),
                         FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),TEXT("ride_markers"));
            Trial.Expect(ProofAudio.Num()==FRideScenario::Last*FRideScenario::SamplesPerTick*4&&RidePeakPCM>0&&
                         FFileHelper::SaveArrayToFile(ProofAudio,*(RideDir/TEXT("RideStereo.pcm"))),TEXT("ride_stereo"));
            UE_LOG(LogTemp,Display,TEXT("ARENA_RIDE_FILM hz=30 ticks=840 extra=%d samples=%d peak=%d"),
                   ExtraPresent,ProofAudio.Num()/4,RidePeakPCM);
        }
        UE_LOG(LogTemp,Display,TEXT("ARENA_RIDE_END failures=%d frames=%d peak_cm=%.2f dir=%s"),
               Trial.Failed,Present,RidePeakCm,*RideDir);
        FPlatformMisc::RequestExitWithStatus(false,Trial.Failed?1:0);
    }
}

int TrialKeys(){
    if(RideCheck){
        Title=false;Entrance=Intro=0;
        const int N=++CheckFrame;
        if(FRideScenario::Start(N))Director.Fresh=true;
        return FRideScenario::Keys(Duel,N);
    }
    using namespace Sand;
    if(Pebbles&&!CheckFrame)CheckFrame=1650;
    const int N=++CheckFrame;
    // Consume one completed pose per fixed physics tick. Sampling a pending
    // evaluation twice turns the next two-frame sweep into a one-frame kick.
    if(N>=1651&&Hero.Skin&&Hero.Skin->IsRunningParallelEvaluation())
        Hero.Skin->HandleExistingParallelEvaluationTask(true,true);
    Title=false;Entrance=Intro=0;
    auto& G=Duel;
    auto& A=G.a;
    auto& B=G.b;
    const auto StagePair=[&](float Gap){
        G.level=1;G.climate.forced=Climate::Clear;G.round();
        G.yaw=Tau*.25f;G.think=95;G.climate.thunder=90;
        A.p={0,-.5f*Gap,0};B.p=A.p+V{0,Gap,0};
        A.face={0,1,0};B.face={0,-1,0};B.root=95;B.skill=.93f;
    };
    if(N==1)StagePair(3.12f);
    if(!Survey&&(N==101||N==201)){
        G.climate.forced=N==101?Climate::Storm:Climate::Winter;
        G.climate.season(1);G.climate.thunder=90;
    }
    if(Survey)return 0;
    if(N==301||N==601||N==836||N==1160||N==SoleStart||N==1491)StagePair(1.79f);
    if(N==318){B.target=Chest;B.start(Slash,.88f,true);}
    if(N==414){A.target=Chest;A.start(Thrust,.55f,false);}
    if(N==495){B.target=Leg;B.start(Slash,.8f,true);}
    if(N==614||N==692){B.target=Arm;B.start(Slash,.96f,true);}
    if(N==845||N==901){A.target=Leg;A.start(Slash,.84f,false);}
    if(N==1160)B.breath=16;
    if(N==1172){A.target=Chest;A.start(Thrust,1,false);}
    if(N==SoleStart){
        A.p={};A.face={1,0,0};G.yaw=0;B.p={30,20,0};
    }
    if(N==PlantStone){
        const auto& Pose=Hero.Pose->GroundResult;
        Trial.Rock=Pose.Forefoot[1];
        Trial.Rock.Z=Terrain.sand(float(Trial.Rock.X),float(Trial.Rock.Y));
        auto* Model=Island<UStaticMesh>(TEXT("Sculptures/SM_Fieldstone1"));
        auto* Pebble=NewObject<UStaticMeshComponent>(Hero.Skin->GetOwner());
        Pebble->SetStaticMesh(Model);
        Pebble->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        const FBox Bounds=Model->GetBoundingBox();
        const FVector Scale=FVector(13.2,10,3.1)/Bounds.GetSize();
        Pebble->SetWorldScale3D(Scale);
        Pebble->SetWorldLocation(Trial.Rock+FVector(0,0,.62)-Bounds.GetCenter()*Scale);
        Pebble->RegisterComponent();
        Terrain.add({float(Trial.Rock.X),float(Trial.Rock.Y),1,0,6.6f,5,2.17f});
    }
    if(N==1491){
        A.p={Standards[0].x+.32f,Standards[0].y-5.1f,0};B.p={102,38,0};
        G.yaw=Tau*.25f;A.face={0,1,0};
    }
    const auto PlantLoose=[&](V Site,float Radius){
        Trial.Loose=Gravel.Place(Site,Radius,0,.62f);
        Trial.Miss=Gravel.Place({Site.x,-.67f,0},Radius,1,.94f);
        Trial.Origin=WorldPoint(Gravel.Field.stones[Trial.Loose].p);
    };
    if(N==1651){
        StagePair(20);
        A.p={-1.7f,0,0};B.p={18,0,0};A.face={1,0,0};G.yaw=0;
        // Match the isolated and full runs. Reset only the initial gait phase.
        Hero.Cycle=0;
        if(Pebbles){
            // Keep explicit placement overrides for manual near-miss checks.
            float Along=.232f,Cross=.145f,Radius=.049f;
            const bool XSet=FParse::Value(FCommandLine::Get(),TEXT("GravelX="),Along);
            const bool YSet=FParse::Value(FCommandLine::Get(),TEXT("GravelY="),Cross);
            const bool SizeSet=FParse::Value(FCommandLine::Get(),TEXT("GravelRadius="),Radius);
            if(XSet||YSet||SizeSet)PlantLoose({cap(Along,-.9f,.9f),cap(Cross,-.28f,.28f),0},
                cap(Radius,.035f,.084f));
        }
    }
    if(N>=1690&&N<1727){
        const auto& Prior=Gravel.Track[2];
        if(Trial.Loose<0&&Prior.Valid&&Hero.Pose&&Hero.Pose->GroundResult.Evaluated){
            const auto Toe=Gravel.Metric(Hero.Pose->GroundResult.ToeBox[1]);
            V Site;
            if(FTrial::KickSite(Prior.P,Toe,Site)){
                PlantLoose(Site,FTrial::TestRadius);
                UE_LOG(LogTemp,Display,TEXT("TECH_KICK_SITE frame=%d from=%s to=%s centre=%s"),
                    N,*WorldPoint(Prior.P).ToCompactString(),*WorldPoint(Toe).ToCompactString(),
                    *Trial.Origin.ToCompactString());
            }
        }
        return Sand::Forward;
    }
    if(N>=318&&N<368&&B.swing>0&&B.swing<.5f)return Guard;
    if(N>=545&&N<598)return Right;
    if(N>=742&&N<=825)return Guard;
    if(N>=1495&&N<1562)return Sand::Forward;
    return 0;
}

void TrialView(const FPerformer& Opponent,FVector& Eye,FVector& Aim,float& Lens,FPostProcessSettings& Post){
    if(RideCheck){RideView(Opponent,Eye,Aim,Lens,Post);return;}
    const int N=CheckFrame;
    auto& G=Duel;
    const FVector P=WorldPoint(G.a.p),Q=WorldPoint(G.b.p);
    const auto& Pose=Hero.Pose->GroundResult;
    if(Pose.Evaluated)++Trial.Poses;
    if(Survey){
        if(N<64){
            Eye=P+FVector(6920,1640,1630);Aim=P+FVector(-1700,0,790);Lens=76;
        }else if(N<123){
            Eye=P+FVector(482,-187,83);Aim=P+FVector(0,126,102);Lens=63;
        }else if(N<171){
            Eye=P+FVector(302,-35,22);Aim=P+FVector(-122,111,88);Lens=63;
        }else if(N<217){
            Eye=P+FVector(5301,-823,630);Aim=P+FVector(-100,214,1531);Lens=82;
        }else if(N<270){
            Eye=FVector(-4975,-2689,5678);Aim=FVector(-8790,803,1910);Lens=82;
        }else if(N<321){
            const FVector Out(.92718,.37461,0);
            Eye=Out*11990+FVector(0,0,497);Aim=Out*12724+FVector(0,0,593);Lens=68;
        }else if(N<371){
            Eye=FVector(-9980,425,273);Aim=FVector(-12240,0,495);Lens=65;
        }else if(N<421){
            Eye=P+FVector(283,-173,139);Aim=P+FVector(0,142,109);Lens=74;
        }else{
            Eye=P+FVector(103,162,156);Aim=P+FVector(0,4,143);Lens=39;
        }
        Post.DepthOfFieldFocalDistance=(Eye-Aim).Length();
        Post.DepthOfFieldFstop=11;
        for(int Frame:{42,61,102,154,203,255,311,361,411,461}){
            if(N==Frame)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Forum%04d.png"),N),false,false);
        }
        if(N>=468){
            UE_LOG(LogTemp,Display,TEXT("ARENA_SURVEY_END tracks=%d sky=%d stamps=%d"),int(Weather.HasTracks),int(Weather.Sky!=nullptr),Tracks.Steps);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(N<55){
        Eye=P+FVector(6920,1640,1630);
        Aim=P+FVector(-1700,0,790);Lens=76;
    }else if(N<=300){
        Eye=P+FVector(482,-187,83);Aim=P+FVector(0,126,102);Lens=63;
    }else if(N<403){
        Eye=P+FVector(418,43,134);Aim=P+FVector(0,78,131);Lens=53;
    }else if(N<495){
        Eye=Q+FVector(284,-164,124);Aim=Q+FVector(0,-47,125);Lens=46;
    }else if(N<601){
        Aim=(P+Q)*.5+FVector(0,0,67);Eye=Aim+FVector(373,-44,-22);Lens=61;
        if(N>=558&&N<=590)Trial.Speed=FMath::Max(Trial.Speed,G.a.speed);
    }else if(N<836){
        Aim=P+FVector(0,15,N<684?126.:103.);
        Eye=Aim+FVector(-263,111,7);Lens=55;
    }else if(N<1160){
        Aim=Q+FVector(0,-13,N<=1040?84.:58.);
        Eye=Aim+FVector(304,-155,-16);Lens=57;
    }else if(N<SoleStart){
        Aim=Q+FVector(0,-26,86);Eye=Aim+FVector(310,-212,17);Lens=53;
        if(Opponent.Fallen&&Opponent.Skin->IsSimulatingPhysics("pelvis")){
            const float Height=float(Opponent.Skin->GetSocketLocation("pelvis").Z);
            Trial.Drop=FMath::Min(Trial.Drop,Height);
            if((Trial.Simulated++%8)==0||N==SoleStart-2){
                UE_LOG(LogTemp,Display,TEXT("TECH_FALL frame=%d hip=%.3f vz=%.2f"),N,Height,
                    Opponent.Skin->GetPhysicsLinearVelocity("pelvis").Z);
            }
        }
    }else if(N<1491){
        Aim=(N<PlantStone?Pose.Forefoot[1]:Trial.Rock)+FVector(-4,0,4.2);
        Eye=Aim+FVector(18,53,5);Lens=41;
        if(N>=PlantStone){
            if(N==1460||N==1480){
                UE_LOG(LogTemp,Display,TEXT("TECH_SOLE frame=%d fore=%s %s stone=%s dent=%.4f/%.4f"),N,
                    *Pose.Forefoot[0].ToCompactString(),*Pose.Forefoot[1].ToCompactString(),
                    *Trial.Rock.ToCompactString(),Pose.Dent[0],Pose.Dent[1]);
            }
            Trial.Bend=FMath::Max(Trial.Bend,Pose.Dent[1]);
            Trial.Other=FMath::Max(Trial.Other,Pose.Dent[0]);
        }
    }else if(N<=1650){
        Aim=P+FVector(0,20,114);Eye=Aim+FVector(-324,208,6);Lens=52;
        Trial.Lean=FMath::Min(Trial.Lean,Pose.Side);
        if(N>=1635)Trial.Recovered=FMath::Max(Trial.Recovered,FMath::Abs(Pose.Side));
        if(N==1650)Trial.Expect(Trial.Lean<-.015f&&Trial.Recovered<.012f,TEXT("shoulder"));
    }else if(Trial.Loose<0){
        // A missing or stale foot pose is itself a failed setup. Never
        // manufacture a kick or index a stone that was not placed.
        Aim=FVector(-7,14,16);Eye=Aim+FVector(41,159,22);Lens=52;
        if(N==LastTrial)Trial.Expect(false,TEXT("loose_setup"));
    }else{
        auto& R=Gravel.Field.stones[Trial.Loose];
        const FVector Stone=WorldPoint(R.p);
        if(!Trial.KickFrame&&R.kicks)Trial.KickFrame=N;
        const float At=Trial.KickFrame?Sand::cap((N-Trial.KickFrame)/35.f):0;
        Aim=Stone+FVector(-20+20*At,0,11-7*At);
        Eye=Aim+FVector(41+25*At,159-41*At,22+15*At);
        Lens=52;
        if((N>=1699&&N<=1735&&N%3==0)||N==1850||N==LastTrial){
            UE_LOG(LogTemp,Display,TEXT("TECH_GRAVEL frame=%d root=%s feet=%s %s rock=%s speed=%.3f turn=%.2f strikes=%d foot=%d"),
                N,*P.ToCompactString(),*Pose.Forefoot[0].ToCompactString(),*Pose.Forefoot[1].ToCompactString(),
                *Stone.ToCompactString(),R.v.len(),R.angle,R.kicks,R.lastFoot);
        }
        if(N==LastTrial){
            const auto& NearMiss=Gravel.Field.stones[Trial.Miss];
            Trial.Expect(!NearMiss.kicks&&NearMiss.run==0,TEXT("loose_miss"));
            Trial.Expect(R.kicks==1&&R.lastFoot==1,TEXT("loose_kick"));
            Trial.Expect((Stone-Trial.Origin).Size2D()>16&&R.angle>2&&R.run>.2f,TEXT("loose_roll"));
            if(Weather.HasTracks){
                Trial.Expect(Tracks.Steps>=3&&Tracks.Scuffs>5,TEXT("sand_traces"));
                UE_LOG(LogTemp,Display,TEXT("TECH_TRACKS steps=%d scuffs=%d"),Tracks.Steps,Tracks.Scuffs);
            }
            Trial.Expect(!R.awake&&R.grounded&&R.v.len()<.02f,TEXT("loose_stop"));
        }
    }
    Post.DepthOfFieldFocalDistance=(Eye-Aim).Length();
    Post.DepthOfFieldFstop=N>=SoleStart&&N<1491?12:6.3;
    if(N==89)Trial.Expect(Weather.Ground&&G.climate.water==0&&G.climate.ice==0,TEXT("sand"));
    if(N==195)Trial.Expect(G.climate.water>.6f&&G.climate.rain>.95f,TEXT("rain"));
    if(N==295)Trial.Expect(G.climate.snow>.95f&&G.climate.ice>.56f,TEXT("snow"));
    if(N==363)Trial.Expect(G.parries==1&&Spectators.thrown==23&&Spectators.cheer>.8f,TEXT("parry"));
    if(N==431)Trial.Expect(G.hurtRival==1&&Spectators.cheer>.6f,TEXT("rival_hit"));
    if(N==540)Trial.Expect(G.hurtHero==1&&Spectators.boo>.6f,TEXT("hero_hit"));
    if(N==597)Trial.Expect(G.a.slow>0&&Trial.Speed>.1f&&Trial.Speed<1.5f,TEXT("limp"));
    if(N==818)Trial.Expect(G.a.severed&&!G.a.block&&G.a.warmth<96&&G.debris[3].active&&
        Drops.cursor>0&&Hero.Arm,TEXT("lost_guard"));
    if(N==995)Trial.Expect(G.b.legLost&&G.b.hop>0&&Opponent.Leg,TEXT("balance"));
    if(N==1150)Trial.Expect(G.b.crawling(),TEXT("crawl"));
    if(N==1230)Trial.Expect(G.b.lung>0&&G.b.breath<21,TEXT("breath"));
    if(N==SoleStart-2)Trial.Fell=!G.b.hp&&Opponent.Fallen&&Trial.Simulated>=20&&Trial.Drop<60;
    if(N==1485)Trial.Expect(Trial.Bend>.035f&&Trial.Other<.03f,TEXT("sole"));
    for(int Frame:{42,89,195,295,355,374,429,440,534,577,652,732,776,827,919,960,1040,1152,1230,1378,
                   1423,PlantStone-2,1460,1483,1546,1555,1564,1577,1642,1686,1701,1706,1709,1712,1715,1718,1721,1725,1732,1744,1772,1810,1901}){
        if(Frame!=N)continue;
        UE_LOG(LogTemp,Display,TEXT("TECH frame=%d rain=%.2f wet=%.2f snow=%.2f ice=%.2f cheer=%.2f boo=%.2f petals=%d zone=%d drops=%d speed=%.2f temp=%.1f breath=%.1f foot=%.3f/%.3f side=%.3f"),
            N,G.climate.rain,G.climate.water,G.climate.snow,G.climate.ice,Spectators.cheer,Spectators.boo,
            Spectators.thrown,G.lastContact.zone,G.lastContact.drops,G.a.speed,G.a.warmth,G.b.breath,Pose.Dent[0],Pose.Dent[1],Pose.Side);
        if(!Film)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Trial%04d.png"),N),false,false);
    }
    if(Film){
        const FString Dir=FPaths::ProjectSavedDir()/TEXT("Technical");
        if(N==1)IFileManager::Get().MakeDirectory(*Dir,true);
        if(N%2==1)FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("%05d.png"),N/2),false,false);
        Recorded.atmosphere(Spectators.waveBoo,Spectators.waveCheer,G.climate.rain,G.climate.thunder,0);
        Recorded.gravel(Gravel.Loud,Gravel.Rumble);
        Recorded.trigger(G.sounds,G.impact,Transition);
        int16 Samples[400];
        Recorded.render(Samples,400,G.cheer,false,G.phase,false,false);
        Soundtrack.Append(reinterpret_cast<uint8*>(Samples),sizeof(Samples));
        if(N==LastTrial)FFileHelper::SaveArrayToFile(Soundtrack,*(Dir/TEXT("Soundtrack.pcm")));
    }
    if(N==LastTrial){
        // A premature switch to the shop must fail even if it skips the check frame.
        if(!Pebbles)Trial.Expect(Trial.Fell,TEXT("chaos"));
        UE_LOG(LogTemp,Display,TEXT("ARENA_TRIAL_END failures=%d poses=%d speed=%.3f hip=%.1f dent=%.3f opposite=%.3f side=%.3f recovery=%.4f"),
            Trial.Failed,Trial.Poses,Trial.Speed,Trial.Drop,Trial.Bend,Trial.Other,Trial.Lean,Trial.Recovered);
        FPlatformMisc::RequestExitWithStatus(false,Trial.Failed?1:0);
    }
}
#endif // BBAEBIUS_RIDE_SCENARIO_ONLY
