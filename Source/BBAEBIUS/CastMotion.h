#pragma once
#include "CoreMinimal.h"
#include "Engine/AssetUserData.h"
#include "Animation/AnimInstance.h"
#include "Footing.h"
#include "BodyReaction.h"
#include "Performance.h"
#include "Physique.h"
#include "RideDrive.h"
#include "LastBlow.h"
#include "GripRelay.h"
#include "CollapseCue.h"
#include "CastMotion.generated.h"

// The game thread snapshots both stirrup treads in the rider's component
// space. Animation workers never dereference the horse or the saddle mesh.
struct FTreadPose {
    Sand::SaddleMotion Support;
    FVector Bearing[2]={FVector::ZeroVector,FVector::ZeroVector};
    bool Valid=false,Adjustable=false;
    // Shorten the stirrup leathers, using the identical displacement in the material.
    static constexpr float Shortening=Sand::SaddleFit::Shortening;
    static FVector Ball(){return FVector(Sand::SaddleFit::Toe,0.,-Sand::SaddleFit::Depth);}
};

struct FTreadBinding {
    TWeakObjectPtr<USkeletalMeshComponent> Horse;
    bool Adjustable=false;
#if !UE_BUILD_SHIPPING
    int32 Samples=0;
    double TotalGap=0,MaxGap=0;
#endif
    FVector Front=FVector::ForwardVector,Right=FVector::RightVector;
    FTransform Bind[6];
    FName Bones[6]={"Spine","Chest","Front_Upper_R","Hind_Upper_R","Front_Upper_L","Hind_Upper_L"};
    void Set(USkeletalMeshComponent* Rider,USkeletalMeshComponent* Source,float Heading);
    FTreadPose Read(USkeletalMeshComponent* Rider) const;
};

struct FReinPose {
    int32 Neck[3]={INDEX_NONE,INDEX_NONE,INDEX_NONE};
    FVector LiftAxis=FVector::ForwardVector;
    float Tension=0;
};

// Filled on the game thread. The proxy takes a value copy before evaluation.
struct FArenaGroundFrame {
    Sand::Footing::Patch Stones;
    Sand::Footing::Balance Balance;
    bool Active=false;
    bool ShowSoles=false;
    bool Shuffle=false;
    bool ShieldArm=true;
    float Speed=0;
    Sand::CombatStep::Pose Stance{};
    bool InAir=false;
    void Observe(const Sand::Fighter& F){
        Stance=Active?F.posture.pose:Sand::CombatStep::Pose{};
        InAir=Active&&F.posture.airborne();
        Speed=Active?F.speed:0;
        Shuffle=Active&&!F.swing&&!F.held&&!F.stun&&!F.broken&&!F.posture.busy();
    }
};

struct FArenaGroundResult {
    FVector Forefoot[2]{},Heel[2]{},ToeBox[2]{};
    Sand::CollapseSupport Support;
    float Load[2]{},Dent[2]{},Side=0;
    bool Evaluated=false;
};

// Serialized by Headland's guide builder. Preserve this block when cooking the groom.
UCLASS()
class UInletLockData final : public UAssetUserData
{
    GENERATED_BODY()
public:
    UPROPERTY() TArray<uint8> Points;
    UPROPERTY() TArray<uint8> SkinPlanes;
    UPROPERTY() uint32 SkinChecksum=0;
    UPROPERTY() FVector Center=FVector::ZeroVector;
    UPROPERTY() uint32 Checksum=0;
};

// A directed performance for story scenes. It replaces the combat pose for the
// frames it is set: two takes, an optional upper-body take, hand-authored joint
// turns in each parent's frame, and wrist and sole targets in component space.
struct FStagedPose {
    bool On=false;
    int32 A=0,B=INDEX_NONE,Over=INDEX_NONE;
    float TimeA=0,TimeB=0,TimeOver=0,Mix=1,Layer=0;
    FVector Hip=FVector::ZeroVector;
    FQuat Turn[19];
    // 0 right, 1 left.
    FVector Hand[2]={FVector::ZeroVector,FVector::ZeroVector},Foot[2]={FVector::ZeroVector,FVector::ZeroVector};
    FQuat Palm[2]={FQuat::Identity,FQuat::Identity},Sole[2]={FQuat::Identity,FQuat::Identity};
    bool Paired=false; // both hands on one haft
    bool Clasped=false; // hand goals and palms are given in chest bone space
    float HandWeight[2]={0,0},PalmWeight[2]={0,0},FootWeight[2]={0,0};
    FStagedPose(){for(auto& Q:Turn)Q=FQuat::Identity;}
};

UCLASS(Transient)
class UCastMotion final : public UAnimInstance
{
    GENERATED_BODY()
public:
    static void PrimeMovement();
    UPROPERTY(Transient) TArray<TObjectPtr<UAnimSequence>> Takes;
    int32 Current=0,Previous=0;
    FArenaGroundFrame Ground;
    FArenaGroundResult GroundResult;
    Sand::BodyReaction Body;
    Sand::CollapseCue Collapse;
    Sand::PerformanceCue Cue;
    bool PoleSlide=false;
    Sand::RideDrive Drive;
    FReinPose Rein;
    FTreadBinding Stirrups;
    bool RaisedTack=false;
#if !UE_BUILD_SHIPPING
    FTreadPose Evaluated;
#endif
    // Snapshot of the last evaluated pose for a loose body segment.
    int32 Branch=INDEX_NONE;
    TArray<FTransform> Snapshot;
    Sand::LastBlow::Gesture Coda;
    Sand::GripRelay Relay;
    Sand::Physique Figure;
    FStagedPose Staged;
    float Manner=0,Pace=0; // authored standing habit, faded out by combat
    float Oath=0,SealHand=0,SealLift=0;
    float At=0,From=0,Mix=1,Weight=0,GuardLift=0,Down=0,Stride=0,Seat=0,Lean=0,Crawl=0,Drag=0,Tilt=0,Labor=0,Flinch=0,Crowd=0,Beat=0;
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
    virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override;
};
