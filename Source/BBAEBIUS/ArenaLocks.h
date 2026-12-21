#pragma once
#include "CoreMinimal.h"
#include "Engine/AssetUserData.h"
#include "ArenaLocks.generated.h"

// Serialized schema attached to the private G_Portrait29 package. Keep the
// original property names so the imported guides need no editor re-save.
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

class UGroomAsset;
class UGroomComponent;
class FStrandMotion
{
    struct FState;
    TSharedPtr<FState> State;
public:
    bool Init(UGroomAsset& Asset);
    void Pose(UGroomComponent& Hair,float Clock,float Dt);
    bool Active() const;
};
