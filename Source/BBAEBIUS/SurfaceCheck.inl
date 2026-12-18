// Include inside FArenaRuntime's non-shipping diagnostics. The standalone
// test also exercises the same input schedule and acceptance criteria.
struct FSurfaceScenario {
    struct Plan {float range,yaw;bool heavy;int lower;};
    static constexpr int Cases=2,Attempts=16,Ready=18,Hold=37,Timeout=85,Settle=19;
    int trial=0,age=0,accepted=0;
    bool pole=false;
    unsigned round=0;
    Plan setup{};
    static Plan placement(bool spear,int index){
        // An idle rival always turns to face the hero. Reverse the roles
        // for a rear hit, leaving both forearms intact and fully collidable.
        constexpr Plan club[Attempts]={
            {1.78f, .00f,true,0},{1.74f, .18f,true,0},{1.84f,-.12f,true,0},
            {1.68f,-.17f,true,0},{1.72f, .00f,true,0},{1.59f,.10f,true,0},
            {1.86f, .10f,true,0},{1.82f,-.08f,true,0},
            {1.87f, .32f,false,0},{1.87f,-.32f,false,0},
            {1.95f, .16f,true,0},{1.95f,-.16f,true,0},
            {1.82f, .57f,false,0},{1.82f,-.57f,false,0},
            {1.76f, .76f,true,0},{1.76f,-.76f,true,0}
        };
        // Crouching too early puts a straight point down at the pelvis.
        // Vary the entry into a crouch during the last frames of the swing.
        constexpr Plan point[Attempts]={
            {2.24f,-.12f,true,63},{2.24f,-.12f,true,62},{2.24f,-.12f,true,64},
            {2.24f,-.12f,true,61},{2.24f,-.12f,true,65},{2.24f,-.12f,true,66},
            {2.18f,-.12f,true,63},{2.18f,-.14f,true,62},{2.26f,-.11f,true,64},
            {2.27f,-.135f,true,63},{2.30f,-.11f,true,64},{2.32f,-.13f,true,65},
            {2.19f,-.105f,true,64},{2.17f,-.135f,true,0},{2.29f,-.115f,true,0},
            {2.34f,-.125f,true,0}
        };
        return spear?point[index]:club[index];
    }
    void begin(Sand::Game& g,bool spear,int index){
        age=accepted=0;pole=spear;trial=index;
        setup=placement(pole,trial);
        g.field=g.playerView=true;
        g.extendedStory=g.requestEntry=g.endless=g.veteran=false;
        g.series=Sand::Series::Classic;g.level=pole?1:2;g.purse.mace=false;
        g.upgrades[1]=1;
        g.climate.forced=Sand::Climate::Clear;
        g.round();round=g.boutId;
        if(pole){
            g.a.school=Sand::School::Hoplomachus;
            g.equipGear(g.a,1);
        }
        g.firstView=g.freeLook=false;g.prev=0;
        g.a.p={-.7f,0};g.b.p={-.7f+setup.range,0};
        g.yaw=g.horseYaw=setup.yaw+(pole?0.f:Sand::Tau*.5f);g.a.face=g.forward();g.b.face={-1,0};
        g.parked=g.a.p;g.think=g.b.root=95;g.orbit=0;
    }
    int keys(Sand::Game& g){
        ++age;
        if(!pole){
            // Use the same directional attack entry as a released swing.
            // No requested body part, fabricated sweep or damage callback.
            if(age==Ready+Hold&&g.b.freeToAct()&&!g.b.cool)
                g.b.start(setup.heavy?Sand::Smash:Sand::Swing,.91f,false,
                    trial<8?Sand::BladeLine::High:
                    trial%2?Sand::BladeLine::FromRight:Sand::BladeLine::FromLeft);
            // A forward shield brace moves the elbows clear of a rear
            // strike. The actual shield remains in the swept geometry.
            return trial>=4&&trial<10?Sand::Guard:0;
        }
        const int lower=setup.lower&&age>=setup.lower?Sand::Crouch:0;
        const int attack=age>=Ready&&age<Ready+Hold?Sand::Heavy:0;
        return lower|attack;
    }
    float mouseX()const{return 0;}
    const Sand::Fighter& victim(const Sand::Game& g)const{return pole?g.b:g.a;}
    const Sand::Fighter& wielder(const Sand::Game& g)const{return pole?g.a:g.b;}
    bool matches(const Sand::Game& g,const Sand::WoundMark& mark,int visible,
                 int moved,float displacement)const{
        const auto& b=victim(g);
        const auto& attacker=wielder(g);
        const auto& touch=b.touch(b.touchSerial);
        const int action=pole?Sand::Thrust:setup.heavy?Sand::Smash:Sand::Swing;
        return !accepted&&age<Timeout&&g.boutId==round&&g.traceMelee&&attacker.swingSerial==1&&
               attacker.school==(pole?Sand::School::Hoplomachus:Sand::School::Open)&&
               attacker.weapon==int(!pole)&&b.touchSerial==1&&touch.serial==mark.serial&&
               touch.measured.valid()&&touch.measured.zone==Sand::Chest&&
               !touch.measured.shield&&!touch.guarded&&!touch.parried&&touch.depth>0&&
               touch.action==action&&mark.action==action&&mark.zone==Sand::Chest&&
               mark.kind==(pole?Sand::WoundKind::Puncture:Sand::WoundKind::Bruise)&&
               mark.layer==Sand::WoundLayer::Plate&&mark.depth==touch.depth&&
               mark.point.z>-.07f&&mark.point.z<.32f&&fabsf(mark.normal.z)<.88f&&
               visible==1&&moved>0&&displacement>1.e-6f&&displacement<=.001801f;
    }
    bool complete()const{return accepted&&age>=accepted+Settle;}
    bool expired()const{return !accepted&&age>=Timeout;}
};

#ifndef BBAEBIUS_SURFACE_SCENARIO_ONLY
bool SurfaceCheck=FParse::Param(FCommandLine::Get(),TEXT("ArenaSurfaceCheck"));
FSurfaceScenario SurfaceRun;
int SurfaceCase=0,SurfaceTrial=0,SurfacePasses=0,SurfaceFaults=0;
int SurfaceShots=0,SurfaceWrites=0,SurfaceWait=0,SurfaceRestarts=0;
bool SurfaceNext=false,SurfaceClearing=false,SurfaceDone=false;
FString SurfaceDir,SurfaceFile;
TWeakObjectPtr<UProceduralMeshComponent> SurfacePiece;
int32 SurfaceIndex=INDEX_NONE;
Sand::V SurfaceRest{};

void SurfaceFinish(){
    if(SurfaceDone)return;
    SurfaceDone=true;
    if(SurfacePasses!=FSurfaceScenario::Cases||SurfaceRestarts!=FSurfaceScenario::Cases||
       SurfaceShots<6||SurfaceShots!=SurfaceWrites)++SurfaceFaults;
    UE_LOG(LogTemp,Display,TEXT("ARENA_SURFACE_END passed=%d resets=%d screenshots=%d written=%d failures=%d"),
        SurfacePasses,SurfaceRestarts,SurfaceShots,SurfaceWrites,SurfaceFaults);
    FPlatformMisc::RequestExitWithStatus(false,SurfaceFaults?6:0);
}
int SurfaceKeys(){
    Title=false;Entrance=Intro=0;
    if(SurfaceDone)return 0;
    if(!CheckFrame){
        SurfaceDir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/
            TEXT("SurfaceCheck")/FGuid::NewGuid().ToString());
        UE_LOG(LogTemp,Display,TEXT("ARENA_SURFACE_BEGIN trace=1 forced_damage=0 dir=%s"),*SurfaceDir);
        if(!IFileManager::Get().MakeDirectory(*SurfaceDir,true)){++SurfaceFaults;SurfaceFinish();return 0;}
    }
    if(!SurfaceFile.IsEmpty()){
        if(IFileManager::Get().FileSize(*SurfaceFile)>128){++SurfaceWrites;SurfaceFile.Reset();}
        else if(++SurfaceWait>12){
            UE_LOG(LogTemp,Warning,TEXT("ARENA_SURFACE_MISSING path=%s"),*SurfaceFile);
            ++SurfaceFaults;SurfaceFile.Reset();
        }
    }
    if(!CheckFrame||SurfaceNext){
        SurfaceNext=false;
        SurfaceRun.begin(Duel,SurfaceCase==1,SurfaceTrial);
        Director.First=false;Director.Fresh=true;
    }
    ++CheckFrame;
    if(SurfaceClearing||SurfaceCase==FSurfaceScenario::Cases){++SurfaceRun.age;return 0;}
    return SurfaceRun.keys(Duel);
}
void SurfaceShot(int Stage){
    if(!SurfaceFile.IsEmpty()){++SurfaceFaults;return;}
    SurfaceFile=SurfaceDir/FString::Printf(TEXT("%s_%02d_%d.png"),
        SurfaceRun.pole?TEXT("Spear"):TEXT("Mace"),SurfaceRun.trial,Stage);
    ++SurfaceShots;SurfaceWait=0;
    FScreenshotRequest::RequestScreenshot(SurfaceFile,false,false);
}
void SurfaceView(FPerformer& Opponent,int Visible,FVector& Eye,FVector& Aim,float& Lens,
                 FPostProcessSettings& Post){
    if(SurfaceDone)return;
    const auto& Victim=SurfaceRun.victim(Duel);
    const auto& Attacker=SurfaceRun.wielder(Duel);
    auto& Subject=SurfaceRun.pole?Opponent:Hero;
    const int32 Owner=FCuirassContact::Owner(Duel,Victim);
    if(Owner==INDEX_NONE||!Subject.Skin){++SurfaceFaults;SurfaceFinish();return;}
    const auto& PlateState=Cuirass.Tracks[Owner];
    if(SurfaceRun.age==1){
        if(Visible||PlateState.Count||PlateState.Surface.damage.count||Victim.touchSerial)++SurfaceFaults;
        if(SurfaceIndex!=INDEX_NONE){
            auto* Part=SurfacePiece.Get();
            if(!Part||Part->GetAttachParent()!=Subject.Skin)Part=FCuirassContact::Find(Subject);
            const auto* Section=Part?Part->GetProcMeshSection(0):nullptr;
            if(Section&&Section->ProcVertexBuffer.IsValidIndex(SurfaceIndex)&&
               (FCuirassContact::Metres(Section->ProcVertexBuffer[SurfaceIndex].Position)-SurfaceRest).len()<=1.e-6f)
                ++SurfaceRestarts;
            else ++SurfaceFaults;
            SurfaceIndex=INDEX_NONE;SurfacePiece.Reset();
        }
    }
    if(SurfaceClearing||SurfaceCase==FSurfaceScenario::Cases){
        if(SurfaceRun.age>=3&&SurfaceFile.IsEmpty()){
            if(SurfaceClearing){++SurfaceCase;SurfaceTrial=0;SurfaceClearing=false;}
            if(SurfaceCase==FSurfaceScenario::Cases)SurfaceFinish();
            else SurfaceNext=true;
        }
        return;
    }
    Sand::WoundMark Seen;
    Trace.visible(Duel,Victim,[&](const Sand::WoundMark& Raw){
        if(Raw.serial==Victim.touchSerial)Seen=Cuirass.View(Duel,Subject,Victim,Raw);
    });
    const auto& Hit=Victim.touch(Victim.touchSerial);
    auto& Striker=SurfaceRun.pole?Hero:Opponent;
    if(!SurfaceRun.accepted&&Striker.Sword&&Attacker.swing>.25f&&Attacker.swing<.54f){
        Sand::FallingBlade::Frame Rig;
        FFallingWeapon::Collect(Rig,Striker,Subject,Attacker,Victim,false,true);
        const auto Grip=FFallingWeapon::Point(Striker.Sword->GetComponentLocation());
        for(int32 I=0;I<Rig.count;++I){
            const auto& Capsule=Rig.body[I];
            if(Capsule.zone!=Sand::Chest||Capsule.bone!=2)continue;
            const auto& Spine=Capsule.axis;
            const auto Near=Sand::closest(Rig.blade,Spine);
            const auto AxisPoint=Spine.at(Near.v);
            const float Gap=FMath::Sqrt(Near.dist2)-Spine.radius-Rig.blade.radius;
            UE_LOG(LogTemp,Display,TEXT("ARENA_SURFACE_PATH case=%d trial=%d frame=%d blade=%.3f grip=%.3f,%.3f,%.3f tip=%.3f,%.3f,%.3f axis=%.3f,%.3f,%.3f gap=%.4f"),
                SurfaceCase,SurfaceRun.trial,SurfaceRun.age,Attacker.swing,
                Grip.x,Grip.y,Grip.z,Rig.blade.b.x,Rig.blade.b.y,Rig.blade.b.z,
                AxisPoint.x,AxisPoint.y,AxisPoint.z,Gap);
            break;
        }
    }
    if(!SurfaceRun.accepted&&Victim.touchSerial&&Hit.measured.valid()&&
       SurfaceRun.age<FSurfaceScenario::Timeout){
        int32 Changed=0,Peak=INDEX_NONE;
        float Maximum=0;
        auto* Part=PlateState.Part.Get();
        const auto* Section=Part?Part->GetProcMeshSection(0):nullptr;
        if(Section&&PlateState.Rest.size==Section->ProcVertexBuffer.Num()){
            for(int32 I=0;I<PlateState.Rest.size;++I){
                const auto P=FCuirassContact::Metres(Section->ProcVertexBuffer[I].Position);
                const float D=(P-PlateState.Rest.data[I].p).len();
                if(D>1.e-6f)++Changed;
                if(D>Maximum){Maximum=D;Peak=I;}
            }
        }
        const bool Pass=SurfaceRun.matches(Duel,Seen,Visible,Changed,Maximum);
        UE_LOG(LogTemp,Display,TEXT("ARENA_SURFACE_HIT case=%d attempt=%d age=%d range=%.3f yaw=%.3f action=%d bone=%d zone=%d layer=%d kind=%d visible=%d depth=%.3f closing=%.3f changed=%d max_mm=%.4f pass=%d"),
            SurfaceCase,SurfaceRun.trial,SurfaceRun.age,SurfaceRun.setup.range,SurfaceRun.setup.yaw,
            Hit.action,Hit.measured.bone,Hit.measured.zone,int(Seen.layer),int(Seen.kind),
            Visible,Hit.depth,Hit.measured.closing,Changed,Maximum*1000,int(Pass));
        if(Seen.layer==Sand::WoundLayer::Plate){
            UE_LOG(LogTemp,Display,TEXT("ARENA_SURFACE_POINT case=%d cut=%d xyz=%.3f,%.3f,%.3f normal=%.3f,%.3f,%.3f"),
                SurfaceCase,int(Attacker.cut),Seen.point.x,Seen.point.y,Seen.point.z,
                Seen.normal.x,Seen.normal.y,Seen.normal.z);
        }
        if(Pass){
            SurfaceRun.accepted=SurfaceRun.age;
            SurfaceIndex=Peak;SurfacePiece=Part;SurfaceRest=PlateState.Rest.data[Peak].p;
        }else SurfaceRun.age=FSurfaceScenario::Timeout;
    }
    // Use one frontal lens before and after contact. The final frame
    // follows the struck socket through the follow-through.
    const auto Pose=Subject.Skin->GetSocketTransform(TEXT("spine_01"));
    const FVector Front=WorldPoint(Victim.face).GetSafeNormal()*(SurfaceRun.pole?1.:-1.);
    const FVector Side=FVector::UpVector^Front;
    Aim=Pose.GetLocation()+Front*(SurfaceRun.pole?22.:16.)+FVector(0,0,14);
    if(SurfaceRun.accepted&&Seen.valid()&&Seen.bone>0){
        const auto Frame=Subject.Skin->GetSocketTransform(Subject.Skin->GetBoneName(Seen.bone));
        Aim=Frame.TransformPositionNoScale(WorldPoint(Seen.point));
    }
    // The opponent carries the shield on the left. Look across the
    // weapon side, under the helmet brim, so the chest stays readable.
    Eye=Aim+Front*71.+Side*32.+FVector(0,0,4);
    Lens=42;
    Post.DepthOfFieldFstop=11;
    Post.DepthOfFieldFocalDistance=(Aim-Eye).Length();
    if(SurfaceRun.age==FSurfaceScenario::Ready+FSurfaceScenario::Hold-4)SurfaceShot(0);
    if(SurfaceRun.accepted&&SurfaceRun.age==SurfaceRun.accepted+2)SurfaceShot(1);
    if(SurfaceRun.complete()){
        SurfaceShot(2);
        if(Visible!=1||Seen.layer!=Sand::WoundLayer::Plate||
           Victim.touchSerial!=1||PlateState.Surface.damage.count!=1)++SurfaceFaults;
        // Reset in the same equipment before swapping roles. Check that the
        // old component, not a freshly constructed replacement, was restored.
        ++SurfacePasses;SurfaceClearing=true;SurfaceNext=true;
    }else if(SurfaceRun.expired()){
        UE_LOG(LogTemp,Display,TEXT("ARENA_SURFACE_RETRY case=%d attempt=%d distance=%.3f yaw=%.3f swings=%u contacts=%u"),
            SurfaceCase,SurfaceTrial,SurfaceRun.setup.range,SurfaceRun.setup.yaw,Attacker.swingSerial,Victim.touchSerial);
        if(++SurfaceTrial==FSurfaceScenario::Attempts){
            ++SurfaceFaults;++SurfaceCase;SurfaceTrial=0;
        }
        SurfaceNext=true;
    }
}
#endif
