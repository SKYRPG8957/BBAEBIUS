#pragma once
#include "CoreMinimal.h"
#include "RideDrive.h"
#include "RecoverySupport.h"

// Indices are versioned by Scripts/Retarget.py. Captures are overlays on the
// authored Minwoo tracks, leaving finger and expression channels intact.
enum class ECapture : uint8 {
    FrontA,FrontB,SideR,SideL,BackA,BackB,Limp,ShortStep,Drag,Run,
    Slash,Return,LightToHigh,Double,Reverse,Shove,Protest,Anger,Signal,Seated,Watch,
    Count
};
struct FBodyMotion {
    Sand::RideDrive Drive{};
    Sand::SupportPose Support{};
    float LeftLift=0,RightLift=0,Expansion=0;
    float LookYaw=0,LookPitch=0;
    ECapture Clip=ECapture::Watch;
    float U=0,Strength=0;
    float RightHand=0,LeftHand=0,Impact=0,Recover=0,Prone=0,Gait=0,Phase=0,Attack=0;
    float Inhale=0,Sway=0,Pitch=0,FoldLeg=0,FoldArm=0,Hop=0,HopStep=0;
    float Extension=0,WristHeight=0,WristCross=0;
    float GuardHeight=135,GuardCross=-10;
    bool NoShield=false,NoSword=false,NoRightLeg=false,NoLeftLeg=false;
};

