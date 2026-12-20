// Include inside FArenaRuntime's non-shipping diagnostics. The standalone
// test also exercises the same input schedule and acceptance criteria.
struct FSurfaceScenario {
    struct Plan {float range,yaw;int advance=0;};
    static constexpr int Cases=2,Attempts=16,Ready=18,Hold=37,Timeout=85,Settle=19;
    int trial=0,age=0,accepted=0;
    bool pole=false,hide=false;
    unsigned round=0;
    Plan setup{};
    Sand::Segment lastBlade{};
    int lastAge=0;
    struct Drive {
        float along=0, normal=0, axial=0, incidence=0;
        bool thrust(const Sand::Contact& touch)const{
            // StrikePath's tip and travel criteria plus a direct entry
            // into the visible shell. The combat verdict is untouched.
            return touch.blade>.65f&&axial>.55f&&incidence>.50f;
        }
    };
    static Drive approach(Sand::Segment before,Sand::Segment blade,
                          const Sand::Contact& touch,Sand::V surface){
        if(!(before.radius>0&&blade.radius>0&&touch.valid()&&
             touch.blade>=0&&touch.blade<=1&&surface.len()>.9f))return {};
        const auto velocity=(blade.at(touch.blade)-before.at(touch.blade))*60;
        const auto axis=(blade.b-blade.a).unit(),outward=surface.unit();
        return {Sand::dot(velocity,axis),-Sand::dot(touch.relative,outward),
                Sand::dot(velocity.unit(),axis),-Sand::dot(touch.relative.unit(),outward)};
    }
    struct Layers {
        int peak=-1,outer=0,inner=0,sites=0;
        float depth=0,back=0;
        Sand::V first{},edge{};
        void see(const Sand::Vertex& vertex,Sand::V moved,Sand::V axis,int index){
            const float distance=Sand::dot(vertex.p-moved,axis);
            if(!(distance>1.e-6f))return;
            const float facing=Sand::dot(vertex.n.unit(),axis);
            if(facing<-.5f){++inner;back=fmaxf(back,distance);return;}
            if(!(facing>.5f))return;
            if(distance>depth){depth=distance;peak=index;}
            ++outer;
            // ForgePart duplicates triangle corners. Require an area
            // spanning three distinct positions on the visible surface.
            const auto delta=vertex.p-first;
            if(!sites){first=vertex.p;sites=1;}
            else if(sites==1&&delta.len()>.001f){edge=delta;sites=2;}
            else if(sites==2&&Sand::cross(delta,edge).len()>1.e-6f)sites=3;
        }
    };
    struct HideReport {
        Layers shell;
        int samples=0,wear=0,metal=0,invalid=0;
        float shift=0,edge=0;
        void read(const Sand::Vertex& rest,Sand::V coarse,Sand::V rendered,Sand::V outward,
                  Sand::V contact,int face,bool corner,float baseAlpha,float alpha,float tintDelta){
            const float change=(rendered-coarse).len();
            if(!std::isfinite(change)||!((rendered-rest.p).len()<=.001801f)){
                ++invalid;
                return;
            }
            ++samples;
            shift=fmaxf(shift,change);
            if(corner||(rest.p-contact).len()>=.03201f)edge=fmaxf(edge,change);
            if(baseAlpha<127&&fabsf(baseAlpha-alpha)>1.01f)++metal;
            if(tintDelta>3)++wear;
            shell.see(rest,rendered,outward,face);
        }
        bool pass(int expected,float ideal)const{
            return !invalid&&!metal&&wear>0&&samples==expected&&samples>0&&samples<=12288&&
                   shift>1.e-6f&&edge<=1.e-6f&&shell.sites==3&&shell.peak>=0&&ideal>0&&
                   shell.depth>ideal*.50f&&shell.depth<=ideal+1.e-6f;
        }
    };
    Sand::WoundLayer layer()const{return hide?Sand::WoundLayer::Leather:Sand::WoundLayer::Plate;}
    static Plan placement(bool spear,int index){
        // An idle rival always turns to face the hero. Reverse the roles
        // for a rear hit, leaving both forearms intact and fully collidable.
        constexpr Plan club[Attempts]={
            {1.87f,.32f},{1.86f,.31f},{1.89f,.33f},{1.87f,.30f},
            {1.86f,.33f},{1.88f,.32f},{1.87f,.34f},{1.85f,.31f},
            {1.87f,.32f},{1.86f,.30f},{1.87f,.29f},{1.88f,.33f},
            {1.87f,.28f},{1.86f,.34f},{1.88f,.30f},{1.89f,.31f}
        };
        // Approach on the new straight thrust. The previous angled wind-up
        // needed a left yaw correction which now drives the point straight
        // into the upper arm. Keep the normal colliders and test a small
        // fan about the facing, including an uncorrected centreline.
        constexpr Plan point[Attempts]={
            {3.13f,0.f,16},{3.14f,.012f,16},{3.12f,-.012f,16},
            {3.13f,.020f,16},{3.14f,.028f,16},{3.12f,-.020f,16},
            {3.11f,0.f,16},{3.15f,.010f,16},{3.13f,-.028f,16},
            {3.14f,.036f,16},{3.11f,-.036f,16},{3.12f,.018f,16},
            {3.10f,.012f,16},{3.13f,-.044f,16},{3.12f,.044f,16},
            {3.15f,0.f,16}
        };
        return spear?point[index]:club[index];
    }
    void begin(Sand::Game& g,bool spear,int index,bool leather=false){
        age=accepted=0;pole=spear;trial=index;hide=pole&&leather;
        setup=placement(pole,trial);lastAge=0;lastBlade={};
        g.field=g.playerView=true;
        g.extendedStory=g.requestEntry=g.endless=g.veteran=false;
        g.series=Sand::Series::Classic;g.level=pole?1:2;g.purse.mace=false;
        g.upgrades[1]=1;
        g.climate.forced=Sand::Climate::Clear;
        g.round();round=g.boutId;
        if(pole){
            g.a.school=Sand::School::Hoplomachus;
            g.equipGear(g.a,1);
            if(hide){
                g.b.school=Sand::School::Retiarius;
                g.equipGear(g.b,2+unsigned(g.b.slot));
            }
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
                g.b.start(Sand::Swing,.91f,false,Sand::BladeLine::FromLeft);
            // A forward shield brace moves the elbows clear of a rear
            // strike. The actual shield remains in the swept geometry.
            return Sand::Guard;
        }
        const int step=setup.advance&&age>=Ready+Hold-setup.advance&&age<Ready+Hold+20?
            Sand::Forward:0;
        const int attack=age>=Ready&&age<Ready+Hold?Sand::Light:0;
        return step|attack;
    }
    float mouseX()const{return 0;}
    const Sand::Fighter& victim(const Sand::Game& g)const{return pole?g.b:g.a;}
    const Sand::Fighter& wielder(const Sand::Game& g)const{return pole?g.a:g.b;}
    bool matches(const Sand::Game& g,const Sand::WoundMark& mark,int visible,
                 int moved,float displacement)const{
        const auto& b=victim(g);
        const auto& attacker=wielder(g);
        const auto& touch=b.touch(b.touchSerial);
        const int action=pole?Sand::Thrust:Sand::Swing;
        return !accepted&&age<Timeout&&g.boutId==round&&g.traceMelee&&attacker.swingSerial==1&&
               attacker.school==(pole?Sand::School::Hoplomachus:Sand::School::Open)&&
               attacker.weapon==int(!pole)&&b.touchSerial==1&&touch.serial==mark.serial&&
               touch.measured.valid()&&touch.measured.zone==Sand::Chest&&
               !touch.measured.shield&&!touch.guarded&&!touch.parried&&touch.depth>0&&
               touch.action==action&&mark.action==action&&mark.zone==Sand::Chest&&
               mark.kind==(pole?Sand::WoundKind::Puncture:Sand::WoundKind::Bruise)&&
               mark.layer==layer()&&mark.depth==touch.depth&&(!hide||b.school==Sand::School::Retiarius)&&
               mark.point.z>-.07f&&mark.point.z<.32f&&fabsf(mark.normal.z)<.88f&&
               visible==1&&moved>0&&displacement>1.e-6f&&displacement<=.001801f;
    }
    // A swept contact lies between two poses. Report the current weapon
    // envelope and the projection onto the plate separately from the hit.
    static float gap(Sand::Segment blade,Sand::V point){
        return sqrtf(Sand::closest(blade,{point,point,0}).dist2)-blade.radius;
    }
    int capture()const{
        if(age==Ready+Hold-4)return 0;
        if(!accepted)return -1;
        if(age==accepted)return 3;
        if(age==accepted+2)return 1;
        if(age==accepted+Settle)return 2;
        return -1;
    }
    bool complete()const{return accepted&&age>=accepted+Settle;}
    bool expired()const{return !accepted&&age>=Timeout;}
};

#ifndef BBAEBIUS_SURFACE_SCENARIO_ONLY
bool SurfaceCheck=FParse::Param(FCommandLine::Get(),TEXT("ArenaSurfaceCheck"));
bool SurfaceHideCheck=SurfaceCheck&&FParse::Param(FCommandLine::Get(),TEXT("ArenaHideCheck"));
int SurfaceCases=FSurfaceScenario::Cases+int(SurfaceHideCheck);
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
    if(SurfacePasses!=SurfaceCases||SurfaceRestarts!=SurfaceCases||
       SurfaceShots<4*SurfaceCases||SurfaceShots!=SurfaceWrites)++SurfaceFaults;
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
        SurfaceRun.begin(Duel,SurfaceCase>0,SurfaceTrial,SurfaceHideCheck&&SurfaceCase==2);
        Director.First=false;Director.Fresh=true;
    }
    ++CheckFrame;
    if(SurfaceClearing||SurfaceCase==SurfaceCases){++SurfaceRun.age;return 0;}
    return SurfaceRun.keys(Duel);
}
void SurfaceShot(int Stage){
    if(!SurfaceFile.IsEmpty()){++SurfaceFaults;return;}
    const auto* Label=SurfaceRun.hide?TEXT("Hide"):SurfaceRun.pole?TEXT("Spear"):TEXT("Mace");
    if(Stage==3)SurfaceFile=SurfaceDir/FString::Printf(TEXT("%s_%02d_%d_hit.png"),
        Label,SurfaceRun.trial,0);
    else SurfaceFile=SurfaceDir/FString::Printf(TEXT("%s_%02d_%d.png"),
        Label,SurfaceRun.trial,Stage);
    ++SurfaceShots;SurfaceWait=0;
    FScreenshotRequest::RequestScreenshot(SurfaceFile,false,false);
}
// Read the section sent to UE. The undivided vertices in section zero
// alone cannot certify a narrow entry between three sparse leather corners.
FSurfaceScenario::HideReport SurfaceReadHide(const FCuirassContact::FTrack& State,
    const FProcMeshSection& Base,const FProcMeshSection& Detail)const{
    FSurfaceScenario::HideReport Read;
    const auto& Dent=State.Surface.damage.dents[0];
    int32 Cursor=0,Index=0;
    if(!Detail.bSectionVisible||Detail.bEnableCollision||State.Finish.Marks.Num()!=1||
       Detail.ProcVertexBuffer.Num()!=State.Finish.Total||Base.ProcIndexBuffer.Num()!=State.Rest.size){
        ++Read.invalid;
        return Read;
    }
    for(const auto& Face:State.Finish.Faces){
        const int32 I=Face.First,Start=Cursor;
        if(I<0||I+2>=State.Rest.size||I%3||Face.Steps!=6||
           Base.ProcIndexBuffer[I]!=uint32(I)||Base.ProcIndexBuffer[I+1]!=uint32(I)||
           Base.ProcIndexBuffer[I+2]!=uint32(I)){
            ++Read.invalid;
            return Read;
        }
        const auto* Original=State.Rest.data+I;
        const auto* Shape=Base.ProcVertexBuffer.GetData()+I;
        Sand::CuirassFinish::grid(Face.Steps,[&](Sand::V W){
            if(!Detail.ProcVertexBuffer.IsValidIndex(Cursor)){++Read.invalid;return;}
            const auto& Sample=Detail.ProcVertexBuffer[Cursor++];
            auto Blend=[&](const auto& X,const auto& Y,const auto& Z){return X*W.x+Y*W.y+Z*W.z;};
            const auto P=Blend(Original[0].p,Original[1].p,Original[2].p);
            const auto N=Blend(Original[0].n,Original[1].n,Original[2].n).unit();
            const auto Q=FCuirassContact::Metres(Blend(Shape[0].Position,Shape[1].Position,Shape[2].Position));
            const auto& A=Shape[0].Color;
            const auto& B=Shape[1].Color;
            const auto& C=Shape[2].Color;
            const auto& D=Sample.Color;
            const float Delta=fabsf(Blend(A.R,B.R,C.R)-D.R)+fabsf(Blend(A.G,B.G,C.G)-D.G)+
                              fabsf(Blend(A.B,B.B,C.B)-D.B);
            Read.read({P,N,0},Q,FCuirassContact::Metres(Sample.Position),Dent.outward,Dent.center,
                      I,W.x==1||W.y==1||W.z==1,Blend(A.A,B.A,C.A),D.A,Delta);
        },[&](int A,int B,int C){
            if(!Detail.ProcIndexBuffer.IsValidIndex(Index+2)||
               Detail.ProcIndexBuffer[Index]!=uint32(Start+A)||
               Detail.ProcIndexBuffer[Index+1]!=uint32(Start+C)||
               Detail.ProcIndexBuffer[Index+2]!=uint32(Start+B))++Read.invalid;
            Index+=3;
        });
    }
    if(Index!=Detail.ProcIndexBuffer.Num()||Cursor!=State.Finish.Total)++Read.invalid;
    return Read;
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
            bool Restored=true;
            if(SurfaceRun.hide){
                const auto* Detail=Part?Part->GetProcMeshSection(1):nullptr;
                Restored=Part&&Part==SurfacePiece.Get()&&Section&&
                    (!Detail||(!Detail->ProcVertexBuffer.Num()&&!Detail->ProcIndexBuffer.Num()))&&
                    !PlateState.Finish.Total&&!PlateState.Finish.Faces.Num()&&!PlateState.Finish.Marks.Num();
                if(Restored){
                    const auto& Ids=Section->ProcIndexBuffer;
                    Restored=Ids.Num()==Section->ProcVertexBuffer.Num()&&Ids.Num()%3==0;
                    for(int32 I=0;Restored&&I<Ids.Num();I+=3)
                        Restored=Ids[I]==uint32(I)&&Ids[I+1]==uint32(I+2)&&Ids[I+2]==uint32(I+1);
                }
                UE_LOG(LogTemp,Display,TEXT("ARENA_SURFACE_HIDE_RESET restored=%d"),int(Restored));
            }
            if(Restored&&Section&&Section->ProcVertexBuffer.IsValidIndex(SurfaceIndex)&&
               (FCuirassContact::Metres(Section->ProcVertexBuffer[SurfaceIndex].Position)-SurfaceRest).len()<=1.e-6f)
                ++SurfaceRestarts;
            else ++SurfaceFaults;
            SurfaceIndex=INDEX_NONE;SurfacePiece.Reset();
        }
    }
    if(SurfaceClearing||SurfaceCase==SurfaceCases){
        if(SurfaceRun.age>=3&&SurfaceFile.IsEmpty()){
            if(SurfaceClearing){++SurfaceCase;SurfaceTrial=0;SurfaceClearing=false;}
            if(SurfaceCase==SurfaceCases)SurfaceFinish();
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
    Sand::Segment CurrentBlade{};
    if(!SurfaceRun.accepted&&Striker.Sword&&Attacker.swing>.25f&&Attacker.swing<.54f){
        Sand::FallingBlade::Frame Rig;
        FFallingWeapon::Collect(Rig,Striker,Subject,Attacker,Victim,false,true);
        CurrentBlade=Rig.blade;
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
        FSurfaceScenario::Layers Shell;
        auto* Part=PlateState.Part.Get();
        const auto* Section=Part?Part->GetProcMeshSection(0):nullptr;
        if(Section&&PlateState.Rest.size==Section->ProcVertexBuffer.Num()&&PlateState.Surface.damage.count==1){
            const auto Outside=PlateState.Surface.damage.dents[0].outward;
            for(int32 I=0;I<PlateState.Rest.size;++I){
                const auto P=FCuirassContact::Metres(Section->ProcVertexBuffer[I].Position);
                Shell.see(PlateState.Rest.data[I],P,Outside,I);
            }
        }
        bool DetailPass=!SurfaceRun.hide;
        if(SurfaceRun.hide){
            const auto* Detail=Part?Part->GetProcMeshSection(1):nullptr;
            FSurfaceScenario::HideReport Read;
            if(Section&&Detail&&PlateState.Rest.size==Section->ProcVertexBuffer.Num()&&
               PlateState.Surface.damage.count==1){
                Read=SurfaceReadHide(PlateState,*Section,*Detail);
                const float Ideal=PlateState.Surface.damage.dents[0].load*Sand::CuirassSurface::Travel;
                DetailPass=Read.pass(PlateState.Finish.Total,Ideal);
            }
            UE_LOG(LogTemp,Display,TEXT("ARENA_SURFACE_HIDE faces=%d samples=%d wear=%d metal=%d invalid=%d correction_mm=%.4f edge_mm=%.5f coarse_mm=%.4f outer_mm=%.4f pass=%d"),
                PlateState.Finish.Faces.Num(),Read.samples,Read.wear,Read.metal,Read.invalid,
                Read.shift*1000,Read.edge*1000,Shell.depth*1000,Read.shell.depth*1000,int(DetailPass));
            Shell=Read.shell;
        }
        const int32 Changed=Shell.outer,Peak=Shell.peak;
        const float Maximum=Shell.depth;
        UE_LOG(LogTemp,Display,TEXT("ARENA_SURFACE_LAYERS case=%d attempt=%d outer=%d outer_mm=%.4f inner=%d inner_mm=%.4f distinct_triangle=%d"),
            SurfaceCase,SurfaceRun.trial,Shell.outer,Shell.depth*1000,Shell.inner,Shell.back*1000,
            int(Shell.sites==3));
        FSurfaceScenario::Drive MotionAtPlate{};
        if(SurfaceRun.lastAge+1==SurfaceRun.age&&Seen.bone>0&&Seen.layer==SurfaceRun.layer()){
            const auto AnchorPose=Subject.Skin->GetSocketTransform(Subject.Skin->GetBoneName(Seen.bone));
            const auto Outer=FCuirassContact::Metres(AnchorPose.TransformVectorNoScale(WorldPoint(Seen.normal)));
            MotionAtPlate=FSurfaceScenario::approach(SurfaceRun.lastBlade,CurrentBlade,Hit.measured,Outer);
        }
        if(PlateState.Surface.damage.count==1&&Peak!=INDEX_NONE){
            const auto& Dent=PlateState.Surface.damage.dents[0];
            const float Ideal=Dent.load*Sand::CuirassSurface::Travel;
            const float Facing=Sand::dot(PlateState.Rest.data[Peak].n.unit(),Dent.outward);
            UE_LOG(LogTemp,Display,TEXT("ARENA_SURFACE_LOAD case=%d attempt=%d blade=%.3f step_mps=%.3f axial=%.3f shell_mps=%.3f incidence=%.3f ideal_mm=%.4f sampled=%.3f facing=%.3f"),
                SurfaceCase,SurfaceRun.trial,Hit.measured.blade,MotionAtPlate.along,MotionAtPlate.axial,
                MotionAtPlate.normal,MotionAtPlate.incidence,Ideal*1000,Ideal>0?Maximum/Ideal:0.f,Facing);
        }
        const bool Pass=DetailPass&&Shell.sites==3&&SurfaceRun.matches(Duel,Seen,Visible,Changed,Maximum)&&
            (!SurfaceRun.pole||MotionAtPlate.thrust(Hit.measured));
        UE_LOG(LogTemp,Display,TEXT("ARENA_SURFACE_HIT case=%d attempt=%d age=%d range=%.3f yaw=%.3f action=%d bone=%d zone=%d layer=%d kind=%d visible=%d depth=%.3f closing=%.3f changed=%d max_mm=%.4f pass=%d"),
            SurfaceCase,SurfaceRun.trial,SurfaceRun.age,SurfaceRun.setup.range,SurfaceRun.setup.yaw,
            Hit.action,Hit.measured.bone,Hit.measured.zone,int(Seen.layer),int(Seen.kind),
            Visible,Hit.depth,Hit.measured.closing,Changed,Maximum*1000,int(Pass));
        if(Seen.layer==SurfaceRun.layer()){
            UE_LOG(LogTemp,Display,TEXT("ARENA_SURFACE_POINT case=%d cut=%d xyz=%.3f,%.3f,%.3f normal=%.3f,%.3f,%.3f"),
                SurfaceCase,int(Attacker.cut),Seen.point.x,Seen.point.y,Seen.point.z,
                Seen.normal.x,Seen.normal.y,Seen.normal.z);
        }
        if(Pass){
            SurfaceRun.accepted=SurfaceRun.age;
            SurfaceIndex=Peak;SurfacePiece=Part;SurfaceRest=PlateState.Rest.data[Peak].p;
        }else SurfaceRun.age=FSurfaceScenario::Timeout;
    }
    SurfaceRun.lastBlade=CurrentBlade;SurfaceRun.lastAge=SurfaceRun.age;
    // Use one frontal lens before and after contact. The final frame
    // follows the struck socket through the follow-through.
    const auto Pose=Subject.Skin->GetSocketTransform(TEXT("spine_01"));
    const FVector Front=WorldPoint(Victim.face).GetSafeNormal()*(SurfaceRun.pole?1.:-1.);
    const FVector Side=FVector::UpVector^Front;
    Aim=Pose.GetLocation()+Front*(SurfaceRun.pole?22.:16.)+FVector(0,0,14);
    if(SurfaceRun.accepted&&Seen.valid()&&Seen.bone>0){
        const auto Frame=Subject.Skin->GetSocketTransform(Subject.Skin->GetBoneName(Seen.bone));
        Aim=Frame.TransformPositionNoScale(WorldPoint(Seen.point));
        if(SurfaceRun.pole&&Striker.Sword&&SurfaceRun.age<=SurfaceRun.accepted+10){
            Sand::FallingBlade::Frame Shape;
            Sand::FallingBlade::weapon(Shape,Attacker.school,false);
            const auto Edge=FFallingWeapon::Transform(Striker.Sword->GetComponentTransform(),Shape.blade);
            const auto Axis=(Edge.b-Edge.a).unit();
            const auto Delta=Edge.b-FCuirassContact::Metres(Aim);
            const float Along=Sand::dot(Axis,Delta);
            const int Step=SurfaceRun.age-SurfaceRun.accepted;
            const float Slip=Cadence.points[0].slip;
            const float Lateral=(Delta-Axis*Along).len();
            UE_LOG(LogTemp,Display,TEXT("ARENA_SURFACE_RETURN case=%d step=%d shift_mm=%.2f penetration_mm=%.2f lateral_mm=%.2f"),
                SurfaceCase,Step,Slip*1000,Along*1000,Lateral*1000);
            if(!std::isfinite(Along+Lateral+Slip)||Slip<0||Slip>.58f||
               Along>(SurfaceRun.hide?.155f:.092f)||
               (!SurfaceRun.hide&&!Step&&(!(Slip>0)||Lateral>.002f))||
               (!SurfaceRun.hide&&Step==3&&Along>0))++SurfaceFaults;
        }
        if(SurfaceRun.age==SurfaceRun.accepted&&CurrentBlade.radius>0){
            const auto WorldMark=FCuirassContact::Metres(Aim);
            UE_LOG(LogTemp,Display,TEXT("ARENA_SURFACE_ALIGNMENT case=%d attempt=%d age=%d projection_mm=%.2f blade_gap_mm=%.2f tip_mm=%.2f radius_mm=%.2f"),
                SurfaceCase,SurfaceTrial,SurfaceRun.age,(WorldMark-Hit.measured.point).len()*1000,
                FSurfaceScenario::gap(CurrentBlade,WorldMark)*1000,
                (WorldMark-CurrentBlade.b).len()*1000,CurrentBlade.radius*1000);
        }
    }
    // The opponent carries the shield on the left. Look across the
    // weapon side, under the helmet brim, so the chest stays readable.
    Eye=Aim+Front*71.+Side*32.+FVector(0,0,4);
    Lens=42;
    Post.DepthOfFieldFstop=11;
    Post.DepthOfFieldFocalDistance=(Aim-Eye).Length();
    const int32 CaptureStage=SurfaceRun.capture();
    if(CaptureStage>=0)SurfaceShot(CaptureStage);
    if(SurfaceRun.complete()){
        if(Visible!=1||Seen.layer!=SurfaceRun.layer()||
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
