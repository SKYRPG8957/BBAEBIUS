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
#include "CampaignBelt.h"

template<class T> static T* Island(const FString& Name){
    FString Base,Leaf;
    Name.Split(TEXT("/"),&Base,&Leaf,ESearchCase::CaseSensitive,ESearchDir::FromEnd);
    auto* Item=LoadObject<T>(nullptr,*(FString(TEXT("/Game/Headland/"))+Name+TEXT(".")+Leaf));
    checkf(Item,TEXT("Required cast dependency %s missing. Run StageCast.py before cooking."),*Name);
    return Item;
}

struct FPerformer {
    USkeletalMeshComponent* Skin=nullptr;
    UGroomComponent* Hair=nullptr;
    FStrandMotion Silhouette;
    FImpactMotion Momentum;
    Sand::RecoverySupport Recovery;
    int RecoveryId=-1;
    Sand::FacePerformance Expression;
    Sand::FacePose Features;
    FPortraitAct Muscles;
    UMaterialInstanceDynamic* EyeSurface=nullptr;
    int FaceRound=-1;
    float FaceClock=0,FaceYaw=0,FacePitch=0;
    bool NewHit=false;
    void ActFace(const Sand::Game& G,const Sand::Fighter& F,FVector Opponent,float Dt,bool Title);
    bool GuideVerified=false;
    UCastMotion* Pose=nullptr;
    bool Extra=false,Foot=false,OtherFoot=false,SwordArm=false;
    float Saddle=0;
    bool Fallen=false,Arm=false,Leg=false,OtherLeg=false,Head=false;
    int32 Style=-1,Equipment=0;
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
        for(const TCHAR* Name:{TEXT("idle"),TEXT("walk"),TEXT("jog"),TEXT("run"),TEXT("attack"),TEXT("attack2"),
            TEXT("attack3"),TEXT("guard"),TEXT("roll"),TEXT("hurt"),TEXT("dash")}){
            FString Root=Pose->Takes.Num()<4?TEXT("Cast/Portrait24/"):TEXT("Cast/Littoral41/");
            Pose->Takes.Add(Island<UAnimSequence>(Root+TEXT("A_Minwoo_")+Name));
        }
        if(Style<0){
            int Iris=Skin->GetMaterialIndex(TEXT("Eye"));
            if(Iris!=INDEX_NONE)EyeSurface=Skin->CreateDynamicMaterialInstance(Iris);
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
            else {UE_LOG(LogTemp,Warning,TEXT("Field guide metadata unavailable"));}
            Hair->SetGroomAsset(Groom);
            Hair->RegisterComponent();
            Hair->AddTickPrerequisiteComponent(Skin);
        }
        int Cards=Skin->GetMaterialIndex(TEXT("Locks"));
        if(Cards>=0)for(int L=0;L<Model->GetLODNum();L++)Skin->ShowMaterialSection(Cards,Cards,false,L);
        static bool First=true;
        if(First){
            First=false;
            for(int I=0;I<19;I++){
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
            Dye(TEXT("Weave"),TEXT("/Game/BBAEBIUS/Generated/M_ClothShade.M_ClothShade"),Cloth[Style%7]);
        }
        if(Style<10)Equip();
    }
    bool RidingArmed=false;
    struct FTab {
        UProceduralMeshComponent* Mesh=nullptr;
        Sand::V Hinge,Normal;
        float Rest=0,Open=0;
    };
    FTab Tabs[Sand::CampaignBelt::Count];
    UProceduralMeshComponent* Manica[2]={};
    UMaterialInstanceDynamic* Cuff[2]={};
    UMaterialInstanceDynamic* Metal=nullptr;
    FVector LastHinge{};
    float LastWet=-1;
    void Dress(Sand::Mesh& M);
    void Tailor(const Sand::Fighter& F,float Wet,float Dt);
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
    void Update(UWorld* W,const Sand::Fighter& F,int Costume,float Time,float Dt,bool Title,int Gear,const Sand::RideDrive& Balance={},float Wet=0,
                const Sand::CombatBreath::Pose& Air={}){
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
        // Keep the last rendered origin when physics takes over from
        // horseback. Snapping to a standing root drops the body 72 cm.
        const bool OffHorse=F.hp<=0&&Pose->Seat>.5f;
        if(!OffHorse)Skin->SetWorldLocationAndRotation(WorldPoint(F.p)+FVector(0,0,Saddle),Face);
        Pose->Crawl=F.trauma.low;
        Pose->Tilt=F.prone()?0:F.trauma.orientation==2?3.14159f:F.trauma.orientation==3?1.5708f:F.trauma.orientation==4?-1.5708f:0;
        Pose->Labor=F.trauma.fatigue+.65f*(1-F.breath*.01f);
        Pose->Flinch=F.trauma.dizzy;
        Pose->Crawl=Pose->Crawl*Pose->Crawl*(3-2*Pose->Crawl);
        if(Hair&&!F.headLost){
            Silhouette.Pose(*Hair,Time,Dt,Wet);
            if(!GuideVerified&&Silhouette.Active()){
                GuideVerified=true;
                UE_LOG(LogTemp,Display,TEXT("FIELD_STRANDS_UPLOAD_OK guides=2048"));
            }
        }
        Pose->Drag=sinf(Time*6.2f);
        Pose->Seat=F.mounted?1.f:0.f;
        Pose->Lean=Sand::cap(F.speed/15);
        if(!Extra&&!OffHorse)Momentum.Sample(Skin,Dt);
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
            Momentum.Release(Skin,F,OffHorse);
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
        else if(F.feint){Act=F.weapon?Heavy:Cut;U=.31f*F.feintWeight();}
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
        Pose->Weight=FMath::FInterpConstantTo(Pose->Weight,Brace?1.f-.24f*F.trauma.grip:0.f,Dt,Brace?18:6);
        Pose->Down=F.prone()?0:F.legLost?.43f:.23f*F.trauma.limp*(.5f+.5f*sinf(F.step));
        FBodyMotion& M=Pose->Motion;
        float GuardHeight=M.GuardHeight,GuardCross=M.GuardCross;
        M=FBodyMotion{};
        int GuardPart=F.block&&F.guardTime>0?F.guardZone:Sand::Chest;
        float Height=GuardPart==Sand::Leg?84.f:GuardPart==Sand::Head?159.f:GuardPart==Sand::Arm?123.f:135.f;
        M.GuardHeight=FMath::FInterpConstantTo(GuardHeight,Height,Dt,315.f);
        M.GuardCross=FMath::FInterpConstantTo(GuardCross,GuardPart==Sand::Arm?-28.f:-10.f,Dt,176.f);
        const Trauma& Body=F.trauma;
        auto Ease=[](float W){W=Sand::cap(W);return W*W*(3-2*W);};
        M.Drive=Balance;
        M.NoShield=Arm;M.NoSword=SwordArm;
        M.NoRightLeg=F.missingFoot(true);
        M.NoLeftLeg=F.missingFoot(false);
        M.Inhale=Air.frequency>0?cap(Air.expansion*96.f-.41f,-.41f,1.7f):
            sinf(T*(2.35f+1.06f*Body.fatigue)+Style*.7f)*(1+Body.fatigue);
        M.Expansion=100*Air.expansion;
        M.LeftLift=100*Air.leftLift;M.RightLift=100*Air.rightLift;
        if(RecoveryId!=Body.sequence){
            RecoveryId=Body.sequence;Recovery.reset();
        }
        auto Load=Sand::SupportInput::from(F);
        Load.active&=!Extra&&(Load.hopping||Body.falling()||F.prone());
        Load.grounded=Load.hopping||(Body.contact>0&&Body.fallTime>=Body.contact);
        Load.interrupted=F.stun>.05f||F.broken>.1f;
        M.Support=Recovery.update(Dt,Load);
        M.Sway=(.033f*sinf(T*1.21f)+.015f*sinf(T*3.12f))*(1-FMath::Min(1.f,F.speed*.36f));
        M.Pitch=cap(F.speed/6)*.08f+.045f*Body.strain+.076f*F.feintWeight();
        if(Body.contact && (Body.falling()||F.prone())){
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
        if(F.legLost && F.hop>0 && !F.bothLegsLost && !F.trauma.falling()){
            M.Hop=Ease((2.25f-F.hop)*8);
            M.HopStep=F.hop*8.38f;
            Pose->Down=0;
        }
        if(Extra)return;
        Skin->SetMorphTarget("Winter",Style<0?0:.84f);
        for(FName N:{FName("ClaspL"),FName("ClaspR"),FName("FoldL"),FName("FoldR")})Skin->SetMorphTarget(N,.88f);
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
    const auto& Air=G.respiration[&F==&G.a?0:1];
    if(Air.frequency>0)Input.inhalation=cap(.18f+Air.expansion*44.f);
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
        if(EyeSurface)EyeSurface->SetVectorParameterValue(TEXT("EyeLine"),Gaze);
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
