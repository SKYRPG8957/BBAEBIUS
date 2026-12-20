// War Horse by vinish.dev. Six authored actions share one skeleton.
// The rider follows the evaluated spine without parenting his physics to it.
#include "Components/CapsuleComponent.h"
#include "Materials/MaterialParameters.h"
#include "Saddle.h"
#include "ReinMotion.h"
#include "HorsePresentation.h"
struct FWarHorse{
    Sand::ReinMotion Reins;
    Sand::HorsePresentation Presentation;
    float DepartureBob=0;
    const Sand::ManeRain::Coat& Coat()const{return Presentation.weather.state();}
    FTransform ChestBind=FTransform::Identity,HeadBind=FTransform::Identity;
    bool HasTackAnchors=false;
    Sand::Saddle Balance;
    const Sand::RideDrive& Pose()const{return Balance.drive;}
    USkeletalMeshComponent* Horse=nullptr;
    UCastMotion* Move=nullptr;
    UCapsuleComponent* Barrel=nullptr;
    UCapsuleComponent* Neck=nullptr;
    UMaterialInstanceDynamic* Leather=nullptr;
    UMaterialInstanceDynamic* Tread=nullptr;
    float LastWet=-1;
    unsigned LastBout=0;
    FName Back;
    float Facing=0,Bob=0;
    FVector Rest=FVector::ZeroVector;
    template<class T> T* Asset(const TCHAR* Suffix){
        FString N=FString("Warhorse")+Suffix;
        FString Base=TEXT("/Game/BBAEBIUS/Generated/Warhorse/Warhorse/SkeletalMeshes/");
        T* Result=LoadObject<T>(nullptr,*(Base+N+TEXT(".")+N));
        check(Result);
        return Result;
    }
    // Bind both adjustable surfaces together, or leave the original Studio
    // tack in place and keep the animation at the unshortened tread height.
    void FitTack(){
        auto* Harness=ArenaFinish(TEXT("M_RideHarness"));
        auto* Stirrup=ArenaFinish(TEXT("M_RideStirrup"));
        float Unused=0;
        if(!Harness||!Stirrup||!Harness->GetScalarParameterValue(TEXT("Shortening"),Unused)
             ||!Stirrup->GetScalarParameterValue(TEXT("Shortening"),Unused))return;
        int32 StrapIndex=INDEX_NONE,BarIndex=INDEX_NONE;
        for(int32 I=0;I<Horse->GetNumMaterials();++I){
            if(auto* Original=Horse->GetMaterial(I)){
                const FString Slot=Original->GetName();
                if(Slot.Contains(TEXT("Leather")))StrapIndex=I;
                else if(Slot.Contains(TEXT("Steel")))BarIndex=I;
            }
        }
        if(BarIndex==INDEX_NONE||StrapIndex==INDEX_NONE)return;
        auto* Strap=UMaterialInstanceDynamic::Create(Harness,Horse);
        auto* Bar=UMaterialInstanceDynamic::Create(Stirrup,Horse);
        if(!Strap||!Bar)return;
        Leather=Strap;Tread=Bar;
        for(auto* Part:{Leather,Tread})Part->SetScalarParameterValue(TEXT("Shortening"),FTreadPose::Shortening);
        Horse->SetMaterial(StrapIndex,Leather);
        Horse->SetMaterial(BarIndex,Tread);
        Move->RaisedTack=true;
    }
    void Spawn(UWorld* W){
        AActor* Owner=W->SpawnActor<AActor>();
        Horse=NewObject<USkeletalMeshComponent>(Owner);
        Owner->SetRootComponent(Horse);
        auto* Model=Asset<USkeletalMesh>(TEXT(""));
        Horse->SetSkeletalMeshAsset(Model);
        Horse->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Horse->SetAnimInstanceClass(UCastMotion::StaticClass());
        Horse->SetBoundsScale(1.5f);
        Horse->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
        Horse->RegisterComponent();
        Move=CastChecked<UCastMotion>(Horse->GetAnimInstance());
        for(const TCHAR* Action:{TEXT("Idle"),TEXT("Walk"),TEXT("Trot"),TEXT("Gallop"),TEXT("Graze"),TEXT("Rear")})
            Move->Takes.Add(Asset<UAnimSequence>(Action));
        FitTack();
        UE_LOG(LogTemp,Display,TEXT("ARENA_TACK lift_cm=%.2f"),Sand::SaddleFit::lift(Move->RaisedTack));
        Back="Spine";
        auto Ref=[&](FName Bone){
            int Index=Horse->GetBoneIndex(Bone);
            return Index<0?FVector::ZeroVector:Model->GetComposedRefPoseMatrix(Index).GetOrigin();
        };
        Rest=Ref(Back);
        Facing=(Ref("Chest")-Ref("Hips")).Rotation().Yaw;
        // Broad animated contacts in the horse frame. Ragdolls can roll
        // over the flank, while the steering and weapon traces stay independent.
        auto Pad=[&](float Radius,float HalfLength,FVector Center,FVector Axis){
            auto* Shape=NewObject<UCapsuleComponent>(Owner);
            Shape->SetupAttachment(Horse);
            Shape->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Shape->SetCollisionObjectType(ECC_WorldDynamic);
            Shape->SetCollisionResponseToAllChannels(ECR_Ignore);
            Shape->SetCollisionResponseToChannel(ECC_PhysicsBody,ECR_Block);
            Shape->SetGenerateOverlapEvents(false);
            Shape->InitCapsuleSize(Radius,HalfLength);
            const FQuat Yaw=FRotator(0,Facing,0).Quaternion();
            Shape->SetRelativeLocationAndRotation(Yaw.RotateVector(Center),Yaw*FRotationMatrix::MakeFromZ(Axis).ToQuat());
            Shape->RegisterComponent();
            return Shape;
        };
        Barrel=Pad(28.f,90.f,FVector(-4,0,119),FVector::ForwardVector);
        Neck=Pad(19.f,55.f,FVector(82,0,158),FVector(.55,0,.835));
        Move->Rein.Neck[0]=Horse->GetBoneIndex("Neck1");
        Move->Rein.Neck[1]=Horse->GetBoneIndex("Neck2");
        Move->Rein.Neck[2]=Horse->GetBoneIndex("Neck3");
        Move->Rein.LiftAxis=FRotator(0,Facing,0).Vector()^FVector::UpVector;
        const int32 ChestId=Horse->GetBoneIndex(TEXT("Chest"));
        const int32 HeadId=Horse->GetBoneIndex(TEXT("Head"));
        HasTackAnchors=ChestId!=INDEX_NONE&&HeadId!=INDEX_NONE&&
            Move->Rein.Neck[0]!=INDEX_NONE&&Move->Rein.Neck[2]!=INDEX_NONE;
        if(HasTackAnchors){
            ChestBind=FTransform(Model->GetComposedRefPoseMatrix(ChestId)).Inverse();
            HeadBind=FTransform(Model->GetComposedRefPoseMatrix(HeadId)).Inverse();
        }
        UE_LOG(LogTemp,Display,TEXT("WARHORSE back=%s heading=%.1f size=%s"),*Rest.ToString(),Facing,*Model->GetBounds().BoxExtent.ToString());
    }
    float ReinAllowance(){
        if(!HasTackAnchors)return 1;
        // Both anchors and the neck capsule use one evaluated component-space
        // pose. World motion and interpolation of the rider cannot stretch them.
        const FTransform ChestPose=ChestBind*Horse->GetSocketTransform(TEXT("Chest"),RTS_Component);
        const FTransform HeadPose=HeadBind*Horse->GetSocketTransform(TEXT("Head"),RTS_Component);
        const FQuat Basis=FRotator(0,Facing,0).Quaternion();
        const FVector Nose=HeadPose.TransformVectorNoScale(Basis.GetForwardVector());
        const auto Metres=[](const FVector& P){return Sand::V{float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};};
        auto Transform=[&](const FTransform& PoseDelta,Sand::V BindPoint){
            return Metres(PoseDelta.TransformPosition(Basis.RotateVector(WorldPoint(BindPoint))));
        };
        using Fit=Sand::HorsePresentation;
        return Presentation.allowance(Transform(ChestPose,Fit::pommel(true)),Transform(HeadPose,Fit::bit(true)),
            Transform(ChestPose,Fit::pommel(false)),Transform(HeadPose,Fit::bit(false)),
            Metres(Horse->GetSocketTransform(TEXT("Neck1"),RTS_Component).GetLocation()),
            Metres(Horse->GetSocketTransform(TEXT("Neck3"),RTS_Component).GetLocation()),
            float(FMath::Atan2(Nose.Y,Nose.X)));
    }
    float Update(UWorld* W,const Sand::Game& G,float Dt,bool Other=false){
        const bool Visible=Other?G.enemyHorseVisible():G.horseVisible();
        const auto& Animal=Other?G.opposing:G.mount;
        const auto& Opponent=Other?G.a:G.b;
        const bool Resting=Other?G.enemyRest:G.parkedHorse;
        if(LastBout!=G.boutId||!Visible){
            LastBout=G.boutId;
            Balance={};Reins={};Presentation.reset();Bob=DepartureBob=0;
            if(Move)Move->Rein.Tension=0;
        }
        if(!Visible){
            if(Horse){
                Horse->SetVisibility(false);
                Barrel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Neck->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            }
            return 0;
        }
        if(!Horse)Spawn(W);
        if(Move->RaisedTack&&FMath::Abs(G.climate.water-LastWet)>.001f){
            LastWet=G.climate.water;
            for(auto* Part:{Leather,Tread})Part->SetScalarParameterValue(TEXT("Wetness"),LastWet);
        }
        const auto& Rider=Other?G.b:G.a;
        const bool Ridden=Rider.mounted;
        const bool Running=Animal.fled&&!Resting;
        Horse->SetVisibility(true);
        const float Speed=Other?G.enemyHorseSpeed():G.horseSpeed();
        // Wait for the thrown rider to clear the barrel before the horse
        // can push a simulated body. It cannot deal further combat damage.
        const bool Obstacle=Other?(Ridden||Resting||(Animal.fled&&Animal.escapeAge>.55f)):G.horseObstacle();
        for(auto* Shape:{Barrel,Neck}){
            auto Wanted=Obstacle?ECollisionEnabled::PhysicsOnly:ECollisionEnabled::NoCollision;
            if(Shape->GetCollisionEnabled()!=Wanted)Shape->SetCollisionEnabled(Wanted);
        }
        float FacingEnemy=Sand::dot((Opponent.p-Rider.p).unit(),Rider.face);
        const bool Steering=Ridden&&Rider.hp>0&&Opponent.hp>0;
        const float Range=Steering&&G.distance()<4.4f&&FacingEnemy>.44f&&Speed<13.f?ReinAllowance():1.f;
        Move->Rein.Tension=Reins.update(Dt,G.distance(),FacingEnemy,Speed,Steering,Range);
        if(Ridden)Move->Rein.Tension=FMath::Max(Move->Rein.Tension,Sand::cap(Animal.startled*2.f));
        const auto Heading=Ridden?Rider.face:Sand::dir(Other?G.enemyYaw:G.horseYaw);
        Presentation.advance(G.climate,Heading,Speed,Dt);
        FRotator Angle=WorldPoint(Heading).Rotation();Angle.Yaw-=Facing;
        Horse->SetWorldLocationAndRotation(WorldPoint(Ridden?Rider.p:(Other?G.enemyPark:G.parked)),Angle);
        const float Startle=Ridden?FMath::Max(Rider.recoil,Animal.startled):0.f;
        const int Next=Presentation.clip(Ridden||Running,Startle);
        if(Move->Current!=Next){
            Move->From=Move->At;Move->Previous=Move->Current;
            Move->Current=Next;Move->Mix=0;
            if(Next==5)Presentation.phase=0;
        }
        Move->Mix=Sand::cap(Move->Mix+Dt*6);
        float Duration=Move->Takes[Next]->GetPlayLength();
        const float Phase=Presentation.sample(Next,Dt,Duration);
        Move->At=Duration*Phase;
        Balance.step(G,Dt,Phase,Other);
        float Offset=Horse->GetSocketLocation(Back).Z-Rest.Z;
        Bob=FMath::FInterpTo(Bob,FMath::Clamp(Offset,-12.f,12.f),Dt,19);
        // The pelvis and camera descend from the final supported height,
        // independently of the saddle now moving away from the player.
        if(Ridden)DepartureBob=Bob;
        return Sand::Game::seatWeight(Rider,Animal)*(Sand::SaddleFit::Origin+DepartureBob);
    }
};
