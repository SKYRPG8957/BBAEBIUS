// Include inside FArenaRuntime's non-shipping diagnostics. The standalone
// test also exercises the same input schedule and acceptance criteria.
struct FSurfaceScenario {
    struct Plan {float range,yaw;bool heavy;};
    static constexpr int Cases=2,Attempts=10,Ready=18,Hold=37,Timeout=85,Settle=19;
    int trial=0,age=0,accepted=0;
    bool pole=false;
    unsigned round=0;
    Plan setup{};
    static Plan placement(bool spear,int index){
        // The free mace swing rises through the leg first. Hold the wheel
        // and sweep horizontally using the ordinary directional input.
        constexpr Plan club[Attempts]={
            {1.78f,-.06f,true},{1.78f,-.06f,true},{1.73f,0,false},{1.73f,0,false},
            {1.65f,-.09f,true},{1.65f,-.09f,true},{1.84f,.015f,true},{1.84f,.015f,true},
            {1.54f,-.04f,false},{1.54f,-.04f,false}
        };
        constexpr Plan point[Attempts]={
            {2.24f,-.12f,true},{2.22f,-.115f,true},{2.29f,-.125f,true},{2.26f,-.10f,true},
            {2.20f,-.13f,true},{2.32f,-.13f,true},{2.21f,-.09f,true},{2.21f,-.145f,true},
            {2.28f,-.11f,true},{2.31f,-.14f,true}
        };
        return spear?point[index]:club[index];
    }
    void begin(Sand::Game& g,bool spear,int index){
        age=accepted=0;pole=spear;trial=index;
        setup=placement(pole,trial);
        g.field=g.playerView=true;
        g.extendedStory=g.requestEntry=g.endless=g.veteran=false;
        g.series=Sand::Series::Classic;g.level=1;g.purse.mace=!pole;
        g.climate.forced=Sand::Climate::Clear;
        g.round();round=g.boutId;
        if(pole){
            g.a.school=Sand::School::Hoplomachus;
            g.equipGear(g.a,1);
        }
        g.firstView=g.freeLook=false;g.prev=0;
        g.a.p={-.7f,0};g.b.p={-.7f+setup.range,0};
        g.yaw=g.horseYaw=setup.yaw;g.a.face=g.forward();g.b.face={-1,0};
        g.parked=g.a.p;g.think=g.b.root=95;g.orbit=0;
    }
    int keys(){
        ++age;
        const int wheel=!pole&&age>=5&&age<=Ready+Hold+4?Sand::Focus:0;
        const int attack=age>=Ready&&age<Ready+Hold?(setup.heavy?Sand::Heavy:Sand::Light):0;
        return wheel|attack;
    }
    float mouseX()const{
        return !pole&&age==11?(trial%2?32.f:-32.f):0.f;
    }
    bool matches(const Sand::Game& g,const Sand::WoundMark& mark,int visible,
                 int moved,float displacement)const{
        const auto& b=g.b;
        const auto& touch=b.touch(b.touchSerial);
        const int action=pole?Sand::Thrust:setup.heavy?Sand::Smash:Sand::Swing;
        return !accepted&&age<Timeout&&g.boutId==round&&g.traceMelee&&g.a.swingSerial==1&&
               g.a.school==(pole?Sand::School::Hoplomachus:Sand::School::Open)&&
               g.a.weapon==int(!pole)&&b.touchSerial==1&&touch.serial==mark.serial&&
               touch.measured.valid()&&touch.measured.zone==Sand::Chest&&
               !touch.measured.shield&&!touch.guarded&&!touch.parried&&touch.depth>0&&
               touch.action==action&&mark.action==action&&mark.zone==Sand::Chest&&
               mark.kind==(pole?Sand::WoundKind::Puncture:Sand::WoundKind::Bruise)&&
               mark.layer==Sand::WoundLayer::Plate&&mark.depth==touch.depth&&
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
bool SurfaceNext=false,SurfaceDone=false;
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
    if(SurfaceCase==FSurfaceScenario::Cases){++SurfaceRun.age;return 0;}
    return SurfaceRun.keys();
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
    const auto& Victim=Duel.b;
    const int32 Owner=FCuirassContact::Owner(Duel,Victim);
    if(Owner==INDEX_NONE||!Opponent.Skin){++SurfaceFaults;SurfaceFinish();return;}
    const auto& PlateState=Cuirass.Tracks[Owner];
    if(SurfaceRun.age==1){
        if(Visible||PlateState.Count||PlateState.Surface.damage.count||Victim.touchSerial)++SurfaceFaults;
        if(SurfaceIndex!=INDEX_NONE){
            auto* Part=SurfacePiece.Get();
            if(!Part||Part->GetAttachParent()!=Opponent.Skin)Part=FCuirassContact::Find(Opponent);
            const auto* Section=Part?Part->GetProcMeshSection(0):nullptr;
            if(Section&&Section->ProcVertexBuffer.IsValidIndex(SurfaceIndex)&&
               (FCuirassContact::Metres(Section->ProcVertexBuffer[SurfaceIndex].Position)-SurfaceRest).len()<=1.e-6f)
                ++SurfaceRestarts;
            else ++SurfaceFaults;
            SurfaceIndex=INDEX_NONE;SurfacePiece.Reset();
        }
    }
    if(SurfaceCase==FSurfaceScenario::Cases){
        if(SurfaceRun.age>=3&&SurfaceFile.IsEmpty())SurfaceFinish();
        return;
    }
    Sand::WoundMark Seen;
    Trace.visible(Duel,Victim,[&](const Sand::WoundMark& Raw){
        if(Raw.serial==Victim.touchSerial)Seen=Cuirass.View(Duel,Opponent,Victim,Raw);
    });
    const auto& Hit=Victim.touch(Victim.touchSerial);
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
        if(Pass){
            UE_LOG(LogTemp,Display,TEXT("ARENA_SURFACE_POINT case=%d cut=%d xyz=%.3f,%.3f,%.3f normal=%.3f,%.3f,%.3f"),
                SurfaceCase,int(Duel.a.cut),Seen.point.x,Seen.point.y,Seen.point.z,
                Seen.normal.x,Seen.normal.y,Seen.normal.z);
            SurfaceRun.accepted=SurfaceRun.age;
            SurfaceIndex=Peak;SurfacePiece=Part;SurfaceRest=PlateState.Rest.data[Peak].p;
        }else SurfaceRun.age=FSurfaceScenario::Timeout;
    }
    // Use one frontal lens before and after contact. The final frame
    // follows the struck socket through the follow-through.
    const auto Pose=Opponent.Skin->GetSocketTransform(TEXT("spine_01"));
    const FVector Front=WorldPoint(Victim.face).GetSafeNormal();
    const FVector Side=FVector::UpVector^Front;
    Aim=Pose.GetLocation()+Front*22.+FVector(0,0,14);
    if(SurfaceRun.accepted&&Seen.valid()&&Seen.bone>0){
        const auto Frame=Opponent.Skin->GetSocketTransform(Opponent.Skin->GetBoneName(Seen.bone));
        Aim=Frame.TransformPositionNoScale(WorldPoint(Seen.point));
    }
    // The opponent carries the shield on the left. Look across the
    // weapon side, under the helmet brim, so the chest stays readable.
    Eye=Aim+Front*77.+Side*33.+FVector(0,0,-7);
    Lens=47;
    Post.DepthOfFieldFstop=11;
    Post.DepthOfFieldFocalDistance=(Aim-Eye).Length();
    if(SurfaceRun.age==FSurfaceScenario::Ready+FSurfaceScenario::Hold-4)SurfaceShot(0);
    if(SurfaceRun.accepted&&SurfaceRun.age==SurfaceRun.accepted+2)SurfaceShot(1);
    if(SurfaceRun.complete()){
        SurfaceShot(2);
        if(Visible!=1||Seen.layer!=Sand::WoundLayer::Plate||
           Victim.touchSerial!=1||PlateState.Surface.damage.count!=1)++SurfaceFaults;
        ++SurfacePasses;++SurfaceCase;SurfaceTrial=0;SurfaceNext=true;
    }else if(SurfaceRun.expired()){
        UE_LOG(LogTemp,Display,TEXT("ARENA_SURFACE_RETRY case=%d attempt=%d distance=%.3f yaw=%.3f swings=%u contacts=%u"),
            SurfaceCase,SurfaceTrial,SurfaceRun.setup.range,SurfaceRun.setup.yaw,Duel.a.swingSerial,Victim.touchSerial);
        if(++SurfaceTrial==FSurfaceScenario::Attempts){
            ++SurfaceFaults;++SurfaceCase;SurfaceTrial=0;
        }
        SurfaceNext=true;
    }
}
#endif
