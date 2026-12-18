#include "CastMotion.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GroomAsset.h"
#include "GroomComponent.h"
#include "Impact.inl"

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
    UCastMotion* Pose=nullptr;
    FName WoundParent;
    FVector WoundOffset=FVector::ZeroVector;
    FVector DripLocation() const {
        if(!WoundParent.IsNone())return Skin->GetSocketTransform(WoundParent).TransformPosition(WoundOffset);
        return Skin->GetSocketLocation(TEXT("spine_01"))+Skin->GetForwardVector()*14;
    }
    bool Extra=false,Foot=false;
    float Saddle=0;
    bool Fallen=false,Arm=false,Leg=false,OtherLeg=false,Head=false;
    int32 Style=-1,Equipment=0;
    float Pain=0,LastFlash=0,Cycle=0;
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
            Hair=NewObject<UGroomComponent>(Owner);
            Hair->SetupAttachment(Skin,TEXT("head"));
            const FMatrix Ref=Model->GetComposedRefPoseMatrix(Skin->GetBoneIndex(TEXT("head")));
            Hair->SetRelativeTransform(FTransform(Ref).Inverse());
            Hair->AttachmentName=TEXT("head");
            Hair->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Hair->SimulationSettings.bOverrideSettings=true;
            Hair->SimulationSettings.SolverSettings.bEnableSimulation=false;
            Hair->SetGroomAsset(Island<UGroomAsset>(TEXT("Cast/G_Portrait29")));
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
    void Equip();
    void Separate(FName Bone,Sand::V Push);
    int Pieces=0;
    void Weapons(const Sand::Fighter& F,const Sand::Fighter& Enemy,const Sand::Relic& ShieldDrop);
    UProceduralMeshComponent *CastHead=nullptr,*Sword=nullptr,*Shield=nullptr,*Helm=nullptr;
    void Update(UWorld* W,const Sand::Fighter& F,int Costume,float Time,float Dt,bool Title,int Gear){
        if(!Skin || Costume!=Style || Gear!=Equipment || (F.hp>0 && (Fallen || (Foot&&!F.ankle) || (Arm&&!F.severed)||(Leg&&!F.legLost)))){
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
        Pose->Drag=sinf(Time*6.2f);
        Pose->Seat=F.mounted?1.f:0.f;
        Pose->Lean=Sand::cap(F.speed/15);
        auto Lose=[&](bool New,bool& Old,FName Bone){
            if(New&&!Old){Old=true;Separate(Bone,F.push);Skin->HideBoneByName(Bone,PBO_None);}
        };
        Lose(F.ankle,Foot,F.rightFoot?"foot_r":"foot_l");
        Lose(F.severed,Arm,"upperarm_l");Lose(F.legLost,Leg,"thigh_l");
        Lose(F.bothLegsLost,OtherLeg,"thigh_r");Lose(F.headLost,Head,"head");
        if(F.hp<=0){
            Fallen=true;
            Pose->Body={};
            Pose->Weight=Pose->Stride=Pose->Flinch=0;
            Skin->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
            Skin->SetAllBodiesSimulatePhysics(true);
            Skin->SetSimulatePhysics(true);
            Skin->SetAllBodiesPhysicsBlendWeight(1.f);
            if(Foot)Skin->SetAllBodiesBelowPhysicsDisabled(F.rightFoot?"foot_r":"foot_l",true);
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
            if(F.headLost||F.bothLegsLost){
                // The pelvis drops first. Preserve momentum without driving missing joints.
                Skin->AddImpulse(FVector(0,0,-145),TEXT("pelvis"),true);
                if(!Leg)Skin->AddImpulse(-Skin->GetForwardVector()*56,TEXT("calf_l"),true);
                if(!OtherLeg)Skin->AddImpulse(-Skin->GetForwardVector()*56,TEXT("calf_r"),true);
            }
            UE_LOG(LogTemp,Display,TEXT("IMPACT bodies=%d sim=%d hip=%.2f"),Skin->Bodies.Num(),Skin->IsSimulatingPhysics("pelvis"),Skin->GetSocketLocation("pelvis").Z);
            return;
        }
        if(F.flash>LastFlash)Pain=.36f;
        LastFlash=F.flash;Pain=FMath::Max(0.f,Pain-Dt);
        if(!Extra)Pose->Body=Sand::BodyReaction::derive(F,Time,Pain);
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
        const float Ready=(!Title && Act<=Run && !Leg && !Arm)?(Act==Idle?.96f:.68f):0;
        Pose->Stride=FMath::FInterpConstantTo(Pose->Stride,F.mounted&&Act==Idle?1.f:Ready,Dt,Act>=Cut?15:5);
        const bool Brace=!Arm && (F.block || F.recoil>.02f || (F.move==Bash && F.swing>.27f));
        Pose->Weight=FMath::FInterpConstantTo(Pose->Weight,Brace?1.f-.24f*F.trauma.grip:0.f,Dt,Brace?18:6);
        Pose->Down=F.prone()?0:F.legLost?.43f:.23f*F.trauma.limp*(.5f+.5f*sinf(F.step));
        if(Arm)Pose->Weight=0;
        if(Pose->Body.oneLeg)Pose->Down=0;
        if(Extra)return;
        float Grit=cap(Pain*3.4f+F.charging*.6f+F.swing*.32f),Blink=cap(1-fabsf(fmodf(T,3.78f)-2.21f)*13);
        Skin->SetMorphTarget("BlinkR",cap(Blink+Grit*.65f));
        Skin->SetMorphTarget("BlinkL",cap(Blink+Grit*.62f));
        Skin->SetMorphTarget("JawOpen",.045f+(.04f+.09f*(1-F.breath*.01f))*(1+sinf(T*3))+Grit*.32f);
        Skin->SetMorphTarget("ActCheek",Grit*.72f);
        Skin->SetMorphTarget("ActCrease",.24f+Grit*.68f);
        Skin->SetMorphTarget("ActNose",Grit*.65f);
        Skin->SetMorphTarget("Winter",Style<0?0:.84f);
        for(FName N:{FName("ClaspL"),FName("ClaspR"),FName("FoldL"),FName("FoldR")})Skin->SetMorphTarget(N,.88f);
    }
};
