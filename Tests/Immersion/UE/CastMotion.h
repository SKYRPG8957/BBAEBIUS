#pragma once
#include "CoreMinimal.h"
#include "Engine/AssetUserData.h"
#include "Animation/AnimInstance.h"
#include "Recorded.h"
#include "CastMotion.generated.h"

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
    float GuardLift=0;
    int32 Current=0,Previous=0;
    // Snapshot of the last evaluated pose for a loose body segment.
    int32 Branch=INDEX_NONE;
    TArray<FTransform> Snapshot;
    float At=0,From=0,Mix=1,Weight=0,Down=0,Stride=0,Seat=0,Lean=0,Crawl=0,Drag=0,Tilt=0,Labor=0,Flinch=0,Crowd=0,Beat=0;
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
    virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override;
};
