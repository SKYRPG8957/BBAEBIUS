#pragma once
#include "CastMotion.h"

class UGroomAsset;
class UGroomComponent;
class FStrandMotion
{
    struct FState;
    TSharedPtr<FState> State;
public:
    bool Init(UGroomAsset& Asset);
    void Pose(UGroomComponent& Hair,float Clock,float Dt,float Wet);
    bool Active() const;
};
