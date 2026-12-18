#pragma once
#include "CoreMinimal.h"
#include "Engine/AssetUserData.h"
#include "Animation/AnimInstance.h"
#include "Recorded.h"
#include "CastMotion.generated.h"

// The game thread snapshots both stirrup treads in the rider's component
// space. Animation workers never dereference the horse or the saddle mesh.
struct FTreadPose {
    Sand::SaddleMotion Support;
    FVector Bearing[2]={FVector::ZeroVector,FVector::ZeroVector};
    bool Valid=false;
    // Shorten the stirrup leathers, using the identical displacement in the material.
    static constexpr float Shortening=11.25f;
    static FVector Ball(){return FVector(9.25,0.,-11.3);}
};

struct FTreadBinding {
    TWeakObjectPtr<USkeletalMeshComponent> Horse;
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

UCLASS(Transient)
class UCastMotion final : public UAnimInstance
{
    GENERATED_BODY()
public:
    UPROPERTY(Transient) TArray<TObjectPtr<UAnimSequence>> Takes;
    FBodyMotion Motion;
    FReinPose Rein;
    FTreadBinding Stirrups;
#if !UE_BUILD_SHIPPING
    FTreadPose Evaluated;
#endif
    int32 Current=0,Previous=0;
    // Snapshot of the last evaluated pose for a loose body segment.
    int32 Branch=INDEX_NONE;
    TArray<FTransform> Snapshot;
    float At=0,From=0,Mix=1,Weight=0,Down=0,Stride=0,Seat=0,Lean=0,Crawl=0,Drag=0,Tilt=0,Labor=0,Flinch=0,Crowd=0,Beat=0;
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
    virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override;
};
