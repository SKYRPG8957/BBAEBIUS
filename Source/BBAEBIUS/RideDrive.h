#pragma once
#include "RiderBalance.h"

namespace Sand {
// A frame of game input. Evaluate only after the horse animation has
// finished so the pelvis and both boots see the very same contact sample.
struct RideDrive {
    struct Direction {float x=0,y=0;};
    Direction face,stride;
    float hp=0,dt=0,speed=0,phase=0;
    bool mounted=false,reset=false;
    RiderPose evaluate(RiderBalance& body,const SaddleMotion* support=nullptr)const{
        if(reset)body.reset();
        return body.follow(*this,dt,phase,support);
    }
};
}
