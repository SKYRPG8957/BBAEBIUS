#pragma once
#include "CombatStep.h"

namespace Sand {
// Low cuts need a view past the sword arm, even if a torso is already
// visible. All offsets are centimetres on the player's chosen shoulder.
// Critically damped in seconds; no aim or input state belongs to the filter.
struct LowFraming {
    float amount=0,rate=0;
    struct Lift {float across=0,rise=0,lower=0;};
    void reset(){amount=rate=0;}
    Lift step(const CombatStep& stance,float dt,float distance,float shoulder,
              float pitch,float available,bool permit){
        if(!(distance>0&&std::isfinite(distance)&&std::isfinite(pitch)&&
             std::isfinite(shoulder)&&std::isfinite(available))){
            reset();return {};
        }
        const float desired=permit?
            CombatStep::saturate(stance.pose.duck*.91f+(stance.sliding()?1.f:stance.pose.slide)):0;
        if(std::isfinite(dt)&&dt>0){
            const float t=std::fmin(dt,.1f);
            const float omega=desired>=amount?21.f:14.f;
            const float keep=std::exp(-omega*t),gap=amount-desired;
            const float dv=rate+omega*gap;
            amount=CombatStep::saturate(desired+(gap+dv*t)*keep);
            rate=(rate-omega*dv*t)*keep;
            if(desired==0&&amount<.0005f)reset();
        }
        // Avoid swinging a tight boom past the hero, overcompensating
        // while already looking down or adding a second shield correction.
        const float fade=CombatStep::ease((.65f-std::fabs(pitch))/.44f);
        const float mix=fade*amount;
        const float room=std::fmin(1.f,distance/248.f);
        const float wanted=111.f*room*mix;
        const float shift=std::fmax(0.f,wanted-std::fabs(available));
        return {(shoulder<0?-shift:shift),31.f*mix*room,13.f*mix*room};
    }
};
}
