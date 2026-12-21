#pragma once
#include "Duel.h"

namespace Sand {
// The live stance is cleared as soon as the round ends. A supported fall
// can instead start from that fighter's last evaluated low pose. Distances
// are in cm. Leave room for a small buckle even when already on the heels.
struct CollapseSupport {
    float depth=0;
    bool capture(bool planted,const CombatStep::Pose& pose){
        const float d=pose.drop();
        depth=planted&&std::isfinite(d)&&d>.5f?fminf(d,54.f):0.f;
        return depth>0;
    }
    float travel(float drop)const{return drop*(1.f-.75f*(depth/54.f));}
};

// The outcome already belongs to Game. This is only the final transition
// from a supported pose into the rigid bodies, evaluated on the game thread.
struct CollapseCue {
    float age=0,span=0;
    float drop=0,stagger=0,side=0,bend=0,turn=0,head=0,brace=0,weight=0;
    static float smooth(float v){const float t=cap(v);return t*t*(3-2*t);}
    bool step(const Fighter& f,float dt,bool saddle){
        if(f.hp>0){*this={};return false;}
        if(!std::isfinite(dt)||dt<0)dt=0;
        // A body already in the air or on its side has no foot support to
        // fold against. Never stand it up for a second death animation.
        if(saddle||f.headLost||f.mounted||f.ankle||f.bothLegsLost||f.legLost||
           f.cuts[CutPlane::Waist].bone||f.posture.airborne()||f.evading()||
           (f.launch&&f.launch==f.trauma.sequence&&f.trauma.descending()))return false;
        // A lethal smash starts a knockdown on this very tick. Only bypass
        // the transition when support was already lost before the strike.
        if(!span&&f.trauma.low>.26f)return false;
        const auto& hit=f.touch(f.touchSerial);
        const int zone=hit.serial?hit.zone:f.lastZone;
        const bool blow=hit.action==Smash||hit.action==Swing||hit.action==Bash;
        if(!span)span=zone==Head?.47f:zone==Leg?.62f:blow?.73f:hit.serial&&hit.finalBlow?.89f:.94f;
        age+=fminf(dt,.12f);
        if(age>=span)return false;
        const float t=age/span;
        const auto impulse=(f.push.len()>.01f?f.push:f.face*(-1)).unit();
        const float front=dot(impulse,f.face),right=dot(impulse,f.face.right());
        const float lead=zone==Leg||zone==Arm?(hit.right?1.f:-1.f):(right<0?-1.f:1.f);
        // A quick flinch, a held breath, and a second bend as the knees
        // give. Both support and root speed are continuous during the hold.
        const float snap=smooth(t*6.f)*(1-smooth((t-.145f)/.39f));
        const float sink=.24f*smooth(t/.32f)+.76f*smooth((t-.42f)/.58f);
        weight=smooth(t*5.1f);
        drop=(zone==Leg?31.f:zone==Head?23.f:30.f)*sink;
        stagger=front*(2.8f*snap+(blow?7.f:4.f)*sink);
        side=right*(3.f*snap+5.f*sink)+lead*(zone==Leg?5.f:2.f)*sink;
        bend=front*(blow?.31f:.15f)*snap+(zone==Chest?.41f:.21f)*sink;
        turn=lead*(zone==Arm?.32f:.16f)*(snap+sink);
        const float glance=smooth((t-.13f)/.28f)*(1.f-smooth((t-.65f)/.35f));
        head=(zone==Head?-.29f:-.12f)*snap+.39f*sink+(zone==Head?.03f:.23f)*glance;
        if(zone==Arm||zone==Leg)turn+=lead*.16f*glance;
        brace=zone==Chest||zone==Arm?(.28f*sink+.72f*glance):0;
        return true;
    }
};
} // namespace Sand
