#pragma once
#include "CoreMinimal.h"
#include "Engine/AssetUserData.h"
#include "Animation/AnimInstance.h"
#include "Footing.h"
#include "BodyReaction.h"
#include "CastMotion.generated.h"

// Filled on the game thread. The proxy takes a value copy before evaluation.
struct FArenaGroundFrame {
    Sand::Footing::Patch Stones;
    Sand::Footing::Balance Balance;
    bool Active=false;
    bool ShowSoles=false;
    bool Shuffle=false;
    bool ShieldArm=true;
    float Speed=0;
};

struct FArenaGroundResult {
    FVector Forefoot[2]{};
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

UCLASS(Transient)
class UCastMotion final : public UAnimInstance
{
    GENERATED_BODY()
public:
    UPROPERTY(Transient) TArray<TObjectPtr<UAnimSequence>> Takes;
    int32 Current=0,Previous=0;
    FArenaGroundFrame Ground;
    FArenaGroundResult GroundResult;
    Sand::BodyReaction Body;
    // Snapshot of the last evaluated pose for a loose body segment.
    int32 Branch=INDEX_NONE;
    TArray<FTransform> Snapshot;
    float At=0,From=0,Mix=1,Weight=0,Down=0,Stride=0,Seat=0,Lean=0,Crawl=0,Drag=0,Tilt=0,Labor=0,Flinch=0,Crowd=0,Beat=0;
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
    virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override;
};
