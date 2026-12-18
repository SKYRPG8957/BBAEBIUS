#include "CastMotion.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GroomAsset.h"
#include "GroomComponent.h"
#include "ArenaLocks.h"
#include "Impact.inl"
#include "Serialization/MemoryReader.h"
#include "Portrait.inl"
#include "PortraitAct.inl"

template<class T> static T* Island(const FString& Name){
    FString Base,Leaf;
    Name.Split(TEXT("/"),&Base,&Leaf,ESearchCase::CaseSensitive,ESearchDir::FromEnd);
    auto* Item=LoadObject<T>(nullptr,*(FString(TEXT("/Game/Headland/"))+Name+TEXT(".")+Leaf));
    checkf(Item,TEXT("Required cast dependency %s missing. Run StageCast.py before cooking."),*Name);
    return Item;
}

#include "RecoverySupport.h"
struct FPerformer {
    Sand::RecoverySupport Support;
    int LastDrop=-1;
    float HandsFree=1;
    USkeletalMeshComponent* Skin=nullptr;
    UGroomComponent* Hair=nullptr;
    FStrandMotion Silhouette;
    bool GuideVerified=false;
    TWeakObjectPtr<UMaterialInstanceDynamic> Iris;
    bool FreezeExpression=false;
    Sand::FacePerformance Expression;
    Sand::FacePose Features;
    FPortraitAct Muscles;

    int FaceRound=-1;
    float FaceClock=0,FaceYaw=0,FacePitch=0;
    bool NewHit=false;
    void ActFace(const Sand::Game& G,const Sand::Fighter& F,FVector Opponent,float Dt,bool Title);
    UCastMotion* Pose=nullptr;
    bool Extra=false,Foot=false,OtherFoot=false,SwordArm=false;
    float Saddle=0,Measure=3;
    float CatchElapsed=1;
    bool WasFalling=false;
    FVector BoundEdge=FVector::ZeroVector,BoundNormal=FVector::ZeroVector;
    FVector CatchRight=FVector::ZeroVector,CatchLeft=FVector::ZeroVector;
    bool Fallen=false,Arm=false,Leg=false,OtherLeg=false,Head=false;
    int32 Style=-1,Equipment=0;
    float FootMix=0,FootX=0,FootY=0;
    float Pain=0,LastFlash=0,Cycle=0,GroundPhase=0,GroundStride=0;
    enum EAct { Idle,Walk,Jog,Run,Cut,Lunge,Heavy,Block,Roll,Hurt,Dash };
    void Init(UWorld* W,int32 Outfit){
        Style=Outfit;
        AActor* Owner=W->SpawnActor<AActor>();
        Skin=NewObject<USkeletalMeshComponent>(Owner);
        Owner->SetRootComponent(Skin);
        auto* Model=Extra?LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/BBAEBIUS/Generated/SK_Levy.SK_Levy")):nullptr;
        if(!Model)Model=Island<USkeletalMesh>(TEXT("Cast/Littoral41/SK_Minwoo"));
        Skin->SetSkeletalMeshAsset(Model);
        Skin->SetCollisionProfileName(TEXT("Ragdoll"));
        Skin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        if(!Extra)Skin->SetPhysicsAsset(MakeImpactRig(Model,Skin),true);
        else Skin->SetForcedLOD(Model->GetLODNum());
        Skin->SetAnimInstanceClass(UCastMotion::StaticClass());
        Skin->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
        Skin->SetBoundsScale(1.4f);
        Skin->RegisterComponent();
        Pose=CastChecked<UCastMotion>(Skin->GetAnimInstance());
        if(!Extra){
            int32 Slot=Skin->GetMaterialIndex(TEXT("Eye"));
            if(Slot!=INDEX_NONE)Iris=Skin->CreateDynamicMaterialInstance(Slot);
            FLinearColor Line;
            const bool Calibrated=Iris.IsValid()&&Iris->GetVectorParameterValue(FMaterialParameterInfo(TEXT("EyeLine")),Line);
            UE_LOG(LogTemp,Display,TEXT("CAST_GAZE outfit=%d ready=%d"),Style,int(Calibrated));
        }
        for(const TCHAR* Name:{TEXT("idle"),TEXT("walk"),TEXT("jog"),TEXT("run"),TEXT("attack"),TEXT("attack2"),
            TEXT("attack3"),TEXT("guard"),TEXT("roll"),TEXT("hurt"),TEXT("dash")}){
            FString Root=Pose->Takes.Num()<4?TEXT("Cast/Portrait24/"):TEXT("Cast/Littoral41/");
            Pose->Takes.Add(Island<UAnimSequence>(Root+TEXT("A_Minwoo_")+Name));
        }
        if(Style<0){
            Hair=NewObject<UGroomComponent>(Owner);
            Hair->SetupAttachment(Skin,TEXT("head"));
            const FMatrix Ref=Model->GetComposedRefPoseMatrix(Skin->GetBoneIndex(TEXT("head")));
            Hair->SetRelativeTransform(FTransform(Ref).Inverse());
            Hair->AttachmentName=TEXT("head");
            Hair->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Hair->SimulationSettings.bOverrideSettings=true;
            Hair->SimulationSettings.SolverSettings.bEnableSimulation=false;
            auto* Groom=Island<UGroomAsset>(TEXT("Cast/G_Portrait29"));
            if(Silhouette.Init(*Groom))Hair->SetGroomSolver(Skin);
            else UE_LOG(LogTemp,Warning,TEXT("Field guide metadata unavailable"));
            Hair->SetGroomAsset(Groom);
            Hair->RegisterComponent();
            Hair->AddTickPrerequisiteComponent(Skin);
        }
        int Cards=Skin->GetMaterialIndex(TEXT("Locks"));
        if(Cards>=0)for(int L=0;L<Model->GetLODNum();L++)Skin->ShowMaterialSection(Cards,Cards,false,L);
        static bool First=true;
        if(First){
            First=false;
            for(int I=0;I<Model->GetRefSkeleton().GetNum();I++){
                auto T=FTransform(Model->GetComposedRefPoseMatrix(I));
                UE_LOG(LogTemp,Display,TEXT("RIG %d %s %s %s"),I,*Skin->GetBoneName(I).ToString(),*T.GetLocation().ToString(),*T.Rotator().ToString());
            }
            for(auto N:Skin->GetMaterialSlotNames())UE_LOG(LogTemp,Display,TEXT("CAST SLOT %s"),*N.ToString());
        }
        if(Style>=0){
            auto Dye=[this](const TCHAR* Slot,const TCHAR* Path,FLinearColor Tint){
                int32 Part=Skin->GetMaterialIndex(Slot);
                if(Part==INDEX_NONE)return;
                auto* Surface=LoadObject<UMaterialInterface>(nullptr,Path);
                if(Surface)if(auto* MI=Skin->CreateDynamicMaterialInstance(Part,Surface))
                    MI->SetVectorParameterValue("Variation",Tint);
            };
            int Portrait=Style>=10?(5*(Style-10)+3)%6:Style;
            FLinearColor Complexion[]={{.91f,.76f,.66f},{.74f,.54f,.47f},{.24f,.16f,.15f},
                {.64f,.43f,.37f},{.49f,.32f,.27f},{.78f,.62f,.56f}};
            FLinearColor Cloth[]={{.46f,.17f,.115f},{.86f,.65f,.38f},{.27f,.33f,.42f},
                {.61f,.53f,.38f},{.31f,.13f,.145f},{.24f,.31f,.24f},{.93f,.91f,.79f}};
            Dye(TEXT("Skin"),TEXT("/Game/BBAEBIUS/Generated/M_SkinShade.M_SkinShade"),Complexion[Portrait]);
            // The hidden head also leaves vertices blended with the neck.
            // Use the same body surface on the exposed neck and shoulders.
            int32 FaceSlot=Skin->GetMaterialIndex(TEXT("Face"));
            int32 BodySlot=Skin->GetMaterialIndex(TEXT("Skin"));
            if(FaceSlot!=INDEX_NONE&&BodySlot!=INDEX_NONE)
                Skin->SetMaterial(FaceSlot,Skin->GetMaterial(BodySlot));
            Dye(TEXT("Weave"),TEXT("/Game/BBAEBIUS/Generated/M_ClothShade.M_ClothShade"),Cloth[Style%7]);
        }
        if(Style<10)Equip();
    }
    bool RidingArmed=false;
    void Equip();
    void Separate(FName Bone,Sand::V Push);
    int Pieces=0;
    void Weapons(const Sand::Fighter& F,const Sand::Fighter& Enemy,const Sand::Relic& ShieldDrop,const FPerformer* Opponent=nullptr);
    void SocketWound(Sand::Fighter& F){
        if(!Skin||F.hp<=0||!F.bleed)return;
        int Bone=F.lastBone;
        if(F.severed&&F.lastZone==Sand::Arm)Bone=13;
        if(F.disarmed&&F.lastZone==Sand::Arm)Bone=6;
        if(F.lastZone==Sand::Leg){
            if(F.ankle)Bone=F.rightFoot?11:18;
            if(F.legLost)Bone=F.legRight?9:16;
        }
        if(Bone<1||Bone>18)return;
        auto Position=Skin->GetSocketLocation(Skin->GetBoneName(Bone));
        F.woundOffset={float(Position.X*.01)-F.p.x,float(Position.Y*.01)-F.p.y,float(Position.Z*.01)-F.p.z};
        F.trackedWound=true;
    }
    UProceduralMeshComponent *CastHead=nullptr,*Sword=nullptr,*Lance=nullptr,*Shield=nullptr,*Helm=nullptr;
    void Update(UWorld* W,const Sand::Fighter& F,int Costume,float Time,float Dt,bool Title,int Gear){
        if(!Skin || Costume!=Style || Gear!=Equipment || (F.hp>0 && (Fallen || (Foot&&!F.missingFoot(false))||(OtherFoot&&!F.missingFoot(true))||(SwordArm&&!F.disarmed)||(Arm&&!F.severed)||(Leg&&!F.missingLeg(false))||(OtherLeg&&!F.missingLeg(true))))){
            if(Skin)Skin->GetOwner()->Destroy();
            bool InCrowd=Extra;float Height=Saddle;
            *this=FPerformer();Extra=InCrowd;Saddle=Height;
            Equipment=Gear;
            Init(W,Costume);
        }
        if(Fallen)return;
        using namespace Sand;
        auto Face=WorldPoint(F.face).Rotation();
        Skin->SetWorldLocationAndRotation(WorldPoint(F.p)+FVector(0,0,Saddle),Face);
        Pose->Crawl=F.trauma.low;
        Pose->Tilt=F.prone()?0:F.trauma.orientation==2?3.14159f:F.trauma.orientation==3?1.5708f:F.trauma.orientation==4?-1.5708f:0;
        Pose->Labor=F.trauma.fatigue+.65f*(1-F.breath*.01f);
        Pose->Flinch=F.trauma.dizzy;
        Pose->Crawl=Pose->Crawl*Pose->Crawl*(3-2*Pose->Crawl);
        if(Hair&&!F.headLost){
            Silhouette.Pose(*Hair,Time,Dt);
            if(!GuideVerified&&Silhouette.Active()){
                GuideVerified=true;
                UE_LOG(LogTemp,Display,TEXT("FIELD_STRANDS_UPLOAD_OK guides=2048"));
            }
        }
        Pose->Drag=sinf(Time*6.2f);
        Pose->Seat=F.mounted?1.f:0.f;
        Pose->Lean=Sand::cap(F.speed/15);
        auto Lose=[&](bool New,bool& Old,FName Bone){
            if(New&&!Old){Old=true;Separate(Bone,F.push);Skin->HideBoneByName(Bone,PBO_None);}
        };
        Lose(F.ankle&&!F.missingLeg(false)&&F.missingFoot(false),Foot,"foot_l");
        Lose(F.ankle&&!F.missingLeg(true)&&F.missingFoot(true),OtherFoot,"foot_r");
        Lose(F.severed,Arm,"upperarm_l");Lose(F.disarmed,SwordArm,"upperarm_r");
        Lose(F.missingLeg(false),Leg,"thigh_l");Lose(F.missingLeg(true),OtherLeg,"thigh_r");
        Lose(F.headLost,Head,"head");
        if(F.hp<=0){
            Fallen=true;
            Skin->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
            Skin->SetAllBodiesSimulatePhysics(true);
            Skin->SetSimulatePhysics(true);
            Skin->SetAllBodiesPhysicsBlendWeight(1.f);
            if(Foot)Skin->SetAllBodiesBelowPhysicsDisabled("foot_l",true);
            if(OtherFoot)Skin->SetAllBodiesBelowPhysicsDisabled("foot_r",true);
            if(SwordArm)Skin->SetAllBodiesBelowPhysicsDisabled("upperarm_r",true);
            if(Head)Skin->SetAllBodiesBelowPhysicsDisabled("head",true);
            if(Arm)Skin->SetAllBodiesBelowPhysicsDisabled("upperarm_l",true);
            if(Leg)Skin->SetAllBodiesBelowPhysicsDisabled("thigh_l",true);
            if(OtherLeg)Skin->SetAllBodiesBelowPhysicsDisabled("thigh_r",true);
            Skin->WakeAllRigidBodies();
            const FVector Push=WorldPoint(F.push.len()>.1f?F.push:F.face*(-1));
            const double Drive=F.trauma.kick;
            FVector Carry=WorldPoint(F.trauma.arrival).GetClampedToMaxSize(540.);
            Skin->SetAllPhysicsLinearVelocity(Push*(1.65*Drive)+Carry*.65+FVector(0,0,38));
            FName Bone=F.lastZone==Sand::Head&&!Head?"head":F.lastZone==Sand::Leg&&!OtherLeg?"thigh_r":"spine_01";
            Skin->AddImpulse(Push*(2.8*Drive)+FVector(0,0,40),Bone,true);
            UE_LOG(LogTemp,Display,TEXT("IMPACT bodies=%d sim=%d hip=%.2f"),Skin->Bodies.Num(),Skin->IsSimulatingPhysics("pelvis"),Skin->GetSocketLocation("pelvis").Z);
            return;
        }
        NewHit=F.flash>LastFlash;
        if(NewHit)Pain=.36f;
        LastFlash=F.flash;Pain=FMath::Max(0.f,Pain-Dt);
        float T=Time+(Style>=0?1.32f:0);
        int Act=Idle;
        float U=-1;
        if(F.dodge){Act=dot(F.face,F.dashDir)>.4f?Roll:Dash;U=cap(1-F.dodge/.32f);}
        else if(F.swing||F.charging){
            Act=F.move==Thrust||F.move==Bash?Lunge:(F.force>.48f||F.weapon||F.move==Smash)?Heavy:Cut;
            float Contact=Act==Heavy?11.f/24:8.f/17;
            U=F.swing?(F.swing>.38f?Contact*cap(1-(F.swing-.38f)/F.wind):Contact+(1-Contact)*cap(1-F.swing/.38f)):F.charging*.22f;
        }else if(Pain>0||F.stun||F.knock||F.broken){
            Act=Hurt;U=Pain>0?1-Pain/.36f:.55f+.07f*sinf(T*7);
        }else if(F.block||F.recoil)Act=Block;
        else if(!F.mounted && F.speed>.12f)Act=F.speed<1.6f?Walk:F.speed<3.6f?Jog:Run;
        if(Pose->Current!=Act){
            Pose->From=Pose->At;Pose->Previous=Pose->Current;
            Pose->Current=Act;Pose->Mix=0;
            if(Act>Run||Pose->Previous>Run)Cycle=0;
        }
        Pose->Mix=cap(Pose->Mix+Dt*(Act>=Cut?16:8));
        float Span=Pose->Takes[Act]->GetPlayLength();
        if(U<0){
            float Pace=Act>=Walk && Act<=Run?cap(F.speed/(Act==Walk?1.22f:Act==Jog?2.9f:5.65f),.65f,1.28f):1;
            Cycle+=Dt*Pace/Span*(Act>=Walk&&Act<=Run&&dot(F.face,F.stride)<-.2f?-1:1);
            Cycle-=floorf(Cycle);U=Cycle;
        }
        Pose->At=cap(U)*Span;
        const float Ready=(!Title && Act<=Run && !Leg && !OtherLeg && !Arm && !SwordArm)?(Act==Idle?.96f:.68f):0;
        Pose->Stride=FMath::FInterpConstantTo(Pose->Stride,F.mounted&&Act==Idle?1.f:Ready,Dt,Act>=Cut?15:5);
        const bool Brace=!Arm && (F.block || F.recoil>.02f || (F.move==Bash && F.swing>.27f));
        const float LiftTarget=F.block?(F.guardZone==Sand::Head?34.f:F.guardZone==Sand::Leg?-44.f:0.f):0.f;
        Pose->GuardLift=FMath::FInterpConstantTo(Pose->GuardLift,LiftTarget,Dt,210.f);
        Pose->Weight=FMath::FInterpConstantTo(Pose->Weight,Brace?1.f-.24f*F.trauma.grip:0.f,Dt,Brace?18:6);
        Pose->Down=F.prone()?0:F.legLost?.43f:.23f*F.trauma.limp*(.5f+.5f*sinf(F.step));
        FBodyMotion& M=Pose->Motion;
        M=FBodyMotion{};
        const Trauma& Body=F.trauma;
        auto Ease=[](float W){W=Sand::cap(W);return W*W*(3-2*W);};
        if(!Extra&&!F.mounted&&!Leg&&!OtherLeg&&!F.knock&&!F.prone()&&!F.stun&&!F.dodge){
            // Preserve the authored weapon and shield pose, including hits.
            float Across=dot(F.face.right(),F.stride);
            float Along=dot(F.face,F.stride);
            bool Short=F.block||F.held||fabsf(Across)>.48f;
            float Moving=cap(F.speed*3.f);
            FootMix=FMath::FInterpConstantTo(FootMix,Short?Moving:0.f,Dt,9.f);
            if(Short&&Moving>0){
                float Follow=1-expf(-Dt*32.f);
                FootX+=(Along-FootX)*Follow;FootY+=(Across-FootY)*Follow;
            }
            M.Shuffle=FootMix;M.FootPhase=F.step;M.FootX=FootX;M.FootY=FootY;
        }else FootMix=FootX=FootY=0;
        M.NoShield=Arm;M.NoSword=SwordArm;
        M.NoRightLeg=F.missingFoot(true);
        M.NoLeftLeg=F.missingFoot(false);
        M.Inhale=sinf(T*(2.35f+1.06f*Body.fatigue)+Style*.7f)*(1+Body.fatigue);
        M.Sway=(.033f*sinf(T*1.21f)+.015f*sinf(T*3.12f))*(1-FMath::Min(1.f,F.speed*.36f));
        M.Pitch=cap(F.speed/6)*.08f+.045f*Body.strain;
        const bool FallPose=Body.contact&&(Body.falling()||F.prone());
        if(FallPose&&!WasFalling&&!Extra&&!F.mounted){
            // Read the last *displayed* pose once on the game thread.
            // Keep positions relative to the chest so a shove carries both arms.
            const auto Chest=Skin->GetSocketTransform(TEXT("spine_01"),RTS_Component);
            CatchRight=Chest.InverseTransformPosition(Skin->GetSocketTransform(TEXT("hand_r"),RTS_Component).GetLocation());
            CatchLeft=Chest.InverseTransformPosition(Skin->GetSocketTransform(TEXT("hand_l"),RTS_Component).GetLocation());
            CatchElapsed=0;
        }
        if(!Extra){
            if(LastDrop!=Body.sequence){Support.reset();LastDrop=Body.sequence;}
            auto Input=SupportInput::from(F);
            Input.grounded=(FallPose&&!Body.descending())||Input.hopping;
            Input.interrupted=F.swing>0||F.dodge>0;
            const auto Weights=Support.update(Dt,Input);
            HandsFree=FMath::FInterpConstantTo(HandsFree,F.swing?0.f:1.f,Dt,9.f);
            const float Load=F.prone()?1.f:1.f-Ease((Body.recovering()-.44f)/.25f);
            const float Keep=Ease(HandsFree)*Load;
            M.PalmR=Keep*Weights.side[1].palm;
            M.PalmL=Keep*Weights.side[0].palm;
            M.KneeR=Keep*Weights.side[1].knee;
            M.KneeL=Keep*Weights.side[0].knee;
            M.FootR=Keep*Weights.side[1].sole;
            M.FootL=Keep*Weights.side[0].sole;
            if(Weights.stage!=RecoveryStage::Off&&!F.prone()&&!Input.hopping){
                const float Guard=FMath::Min(Weights.side[0].guardScale,Weights.side[1].guardScale);
                Pose->Weight*=FMath::Lerp(1.f,Guard,Keep);
            }
        }
        WasFalling=FallPose;
        if(FallPose&&CatchElapsed<.125f&&!F.mounted){
            CatchElapsed+=Dt;
            M.InheritArms=1-Ease(CatchElapsed/.125f);
            M.LastRight=CatchRight;
            M.LastLeft=CatchLeft;
        }
        if(FallPose){
            bool Variant=((Body.sequence+Style)&1)!=0;
            M.Clip=Body.orientation==1?(Variant?ECapture::FrontB:ECapture::FrontA):
                Body.orientation==3?ECapture::SideR:Body.orientation==4?ECapture::SideL:
                Variant?ECapture::BackB:ECapture::BackA;
            float Rise=Body.recovering();
            float Recover=F.prone()?1.f:1-Ease((Rise-.79f)/.21f);
            M.Strength=Ease(Body.trace(0))*Recover;
            M.RightHand=Ease(Body.trace(1))*Recover;
            M.LeftHand=Ease(Body.trace(2))*Recover;
            M.Impact=Body.bounce();
            M.FoldLeg=Body.fold(0);
            M.FoldArm=Body.fold(1);
            M.U=F.prone()?0:Ease(Rise)*.97f;
            M.Prone=F.prone()?Ease(Rise*1.56f):0.f;
            M.Recover=Rise;
            Pose->Stride=0;Pose->Weight=0;Pose->Down=0;
            GroundStride=FMath::FInterpConstantTo(GroundStride,cap(F.speed*1.45f),Dt,4.f);
            GroundPhase=FMath::Fmod(GroundPhase+Dt*Tau/CrawlPeriod*(.32f+.68f*GroundStride),Tau);
            M.Phase=GroundPhase;
            M.Gait=GroundStride;
            if(F.swing)M.Attack=Ease(1-fabsf((F.swing-.38f)/(F.swing>.38f?F.wind:.38f)));
        }else if(F.swing&&!F.mounted&&!F.prone()&&F.move!=Thrust){
            const bool OffHand=F.move==Bash;
            M.Clip=OffHand?ECapture::Shove:F.severed?ECapture::Double:
                F.force>.58f||F.weapon?ECapture::LightToHigh:
                (F.swingId%3==1)?ECapture::Slash:(F.swingId%3==2)?ECapture::Return:ECapture::Reverse;
            float Phase=F.swing>.38f?1-(F.swing-.38f)/F.wind:2-F.swing/.38f;
            M.U=Phase*.5f;
            M.Strength=Ease(Phase*3)*Ease((2-Phase)*2.38f)*(OffHand?.29f:.62f);
        }else if(Act>=Walk&&Act<=Run&&!F.mounted&&!Leg&&!Pose->Crawl){
            if(Body.limp>.09f){
                M.Clip=Body.limp>.64f?ECapture::Limp:Body.limp>.39f?ECapture::Drag:ECapture::ShortStep;
                M.Strength=cap(Body.limp*.93f);
            }else if(Act==Run && dot(F.face,F.stride)>.65f){
                M.Clip=ECapture::Run;M.Strength=.24f;
            }
            M.U=U;
        }
        if(F.swing&&!F.prone()&&!F.disarmed&&F.move!=Bash){
            float Contact=F.swing>.38f?1-(F.swing-.38f)/F.wind:1-(.38f-F.swing)/.38f;
            M.Extension=Ease((Contact-.22f)/.78f);
            M.WristHeight=F.target==Sand::Head?149.f:F.target==Sand::Leg?78.f:F.target==Sand::Arm?113.f:122.f;
            if(F.mounted)M.WristHeight=F.target==Sand::Leg?93.f:F.target==Sand::Head?133.f:110.f;
            M.WristCross=F.mounted?28.f+cap((F.swing-.38f)*4)*11.f:(F.move==Thrust?0:cap((F.swing-.38f)*4,-1,1)*24);
        }
        if(!F.mounted&&!F.infantryLance&&!F.prone()&&!F.disarmed&&F.move!=Bash&&(F.swing||F.bind)){
            // Keep the grip outside the far shield even at clinch distances.
            float Close=cap((2.02f-Measure)/.94f);
            float Pull=cap((F.swing-.37f)/.19f);
            M.ProtectSide=F.severed?0:cap(FMath::Max(Ease(F.swing*7)*Ease((F.wind+.38f-F.swing)*7),Ease(F.bind*8)));
            M.ReachDepth=FMath::Clamp(Measure*100.f-119.f,10.f,68.f);
            M.ReachDepth=FMath::Max(5.f,M.ReachDepth-Pull*21.f);
            M.Extension=FMath::Max(M.Extension,Close*1.28f*Ease((F.wind+.38f-F.swing)*7)*Ease(F.swing*6));
            M.WristCross+=Close*8.f;
            if(F.bind>0){
                float Return=cap((.35f-F.bind)*7.f);
                M.ReachDepth=FMath::Max(8.f,M.ReachDepth-Return*13.f);
                M.WristHeight=FMath::Lerp(F.target==Sand::Head?149.f:F.target==Sand::Leg?78.f:122.f,113.f,Return);
                M.WristCross=9+Return*18;
                M.Extension=1.08f*Ease(F.bind*6.f);
            }
            M.Extension=FMath::Min(1.10f,M.Extension);
        }
        if(F.legLost && F.hop>0 && !F.bothLegsLost && !F.trauma.falling()){
            M.Hop=Ease((2.25f-F.hop)*8);
            M.HopStep=F.hop*8.38f;
            Pose->Down=0;
        }
        if(Extra)return;
        Skin->SetMorphTarget("Winter",Style<0?0:.84f);
        Skin->SetMorphTarget("ClaspL",Arm?0.f:.88f);
        Skin->SetMorphTarget("ClaspR",SwordArm?0.f:.68f);
    }
};

void FPerformer::ActFace(const Sand::Game& G,const Sand::Fighter& F,FVector Opponent,float Dt,bool Title){
    using namespace Sand;
    if(!Skin||!Pose||Extra||Head)return;
    if(G.level!=FaceRound||G.roundTime<FaceClock){
        Expression.reset(Style<0?0:Style+1);
        FaceRound=G.level;FaceYaw=FacePitch=0;
    }
    FaceClock=G.roundTime;
    const FTransform Skull=Skin->GetSocketTransform("head");
    const FVector Difference=Opponent-Skull.GetLocation();
    const FVector Goal=Skull.GetRotation().UnrotateVector(Difference).GetSafeNormal();
    const FVector Local=Skin->GetComponentQuat().UnrotateVector(Difference);
    const FRotator Aim=Local.Rotation();
    FaceInput Input;
    if(F.hp<=0)Input.state=F.trauma.ending==Condition::Incapacitated?
        FaceState::Unconscious:FaceState::Dead;
    const float Following=Title||F.hp<=0||F.trauma.falling()?0.f:
        cap(float((141.-FMath::Abs(Aim.Yaw))*.027))*cap(1.f-.58f*F.trauma.dizzy);
    const float Blend=1.f-expf(-10.f*cap(Dt,0,.06f));
    const float Turn=cap(float(Aim.Yaw)*.54f,-34,34);
    const float Lift=cap(float(Aim.Pitch)*.55f,-20,16);
    FaceYaw+=(Turn*Following-FaceYaw)*Blend;
    FacePitch+=(Lift*Following-FacePitch)*Blend;
    if(!Fallen){
        Pose->Motion.LookYaw=FaceYaw;
        Pose->Motion.LookPitch=FacePitch;
    }
    Input.lookRight=Following*cap(float(Goal.Y)*2.04f,-1,1);
    Input.lookUp=Following*cap(float(Goal.Z)*2.3f,-1,1);
    Input.cold=cap(G.climate.snow+.22f*G.climate.water);
    Input.effort=cap(1.f-F.breath*.01f+.25f*F.trauma.fatigue+.26f*F.speed/(F.mounted?16.f:6.f));
    Input.airHunger=cap((F.lung?.68f:0.f)+F.trauma.fatigue*.22f+.72f*cap((42-F.breath)/42));
    Input.windup=cap(F.charging*1.68f+F.swing*.96f);
    Input.parry=cap(F.parry*6.5f+(F.block?.41f:0.f));
    Input.impact=!Fallen&&NewHit?1.f:0.f;
    Features=Expression.update(Dt,Input);
    const auto& A=Features;
    const FLinearColor Gaze(.046f*A.pupilRight,-.009f-.028f*A.pupilUp,0,0);
    if(CastHead)Muscles.Play(CastHead,FPortrait::For(Style),Skin,A,Gaze);
    else{
        if(Iris.IsValid())Iris->SetVectorParameterValue(TEXT("EyeLine"),Gaze);
        Skin->SetMorphTarget("BlinkR",A.blinkR);
        Skin->SetMorphTarget("BlinkL",A.blinkL);
        Skin->SetMorphTarget("JawOpen",A.jawOpen);
        Skin->SetMorphTarget("ActCheek",A.cheek);
        Skin->SetMorphTarget("ActCrease",A.crease);
        Skin->SetMorphTarget("ActNose",A.nose);
        Skin->SetMorphTarget("LipsRound",.24f*A.jawOpen);
        Skin->SetMorphTarget("ActPout",.18f*A.cheek);
        Skin->SetMorphTarget("ActStartle",.16f*Input.impact);
    }
}
