#pragma once
#include "Duel.h"

namespace Sand {
// Render-only snapshot. The animation worker consumes the same clock as the
// physical hand socket, keeping one and only one owner even on a long frame.
struct GripRelay {
    bool left=false,fromLeft=false,moving=false;
    float time=0,meet=0,taken=0,sling=0;
    V axis{},centre{}; // actor frame, centre in centimetres
    static float ramp(float a,float b,float phase){
        const float u=cap((phase-a)/(b-a));
        return u*u*(3.f-2.f*u);
    }
    static GripRelay read(const Fighter& f){
        GripRelay r;
        if(!f.weapon||!f.armed()||f.school!=School::Open||!f.hp)return r;
        r.left=f.leftGrip;r.fromLeft=f.passFromLeft;r.moving=f.passing;
        r.sling=r.left?1.f:0.f;
        if(!r.moving)return r;
        const float t=r.time=cap(f.passPhase);
        const float sign=r.fromLeft?-1.f:1.f;
        r.taken=ramp(.38f,.62f,t);
        r.meet=ramp(.045f,.36f,t)*(1-ramp(.64f,.985f,t));
        r.sling=ramp(0,.39f,r.fromLeft?1-t:t);
        // Tilt across the chest and let the receiving hand close under the
        // giving hand before it opens. Palm centres stay a fist apart.
        const float travel=1.f-2.f*ramp(0,1,t);
        const float arc=4*t*(1-t);
        r.centre={39.f+6.f*arc,sign*travel*19.f,120.f+12.f*arc};
        const V upright=V{.48f,.14f*sign*travel,.865f}.unit();
        const V resting=V{.8f,.33f*sign*travel,-.47f}.unit();
        V entry=resting;
        if(f.returnRay.len()>.99f&&t<.36f){
            // Lift out of the previous arc, even for an overhead return.
            // A curved path around the outside prevents a 180-degree snap.
            const float lift=ramp(0,.36f,t);
            entry=f.returnRay;
            const V guide=V{.38f,sign*.87f,.30f}.unit();
            r.axis=(entry*(1-lift)+upright*lift+guide*(2.f*lift*(1.f-lift))).unit();
        }else r.axis=(resting*(1-r.meet)+upright*r.meet).unit();
        return r;
    }
    V palm(bool onLeft)const{
        return centre+axis*(onLeft==fromLeft?5.25f:-5.25f);
    }
    // Weighted contact independently of which socket currently owns the
    // component. Re-parenting at the catch cannot introduce a one-fist pop.
    V tool(V l,V r)const{
        const float alpha=moving?(fromLeft?1.f-taken:taken):float(left);
        return l*alpha+r*(1-alpha);
    }
};
} // namespace Sand
