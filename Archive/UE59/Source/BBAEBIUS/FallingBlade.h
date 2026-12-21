#pragma once
#include "FallMomentum.h"

namespace Sand {
// Bridge from the moving physics capsules to the rotational sweep. No
// authored target is involved. The leading edge may find a shield, shin,
// hand or foot during the same tumble.
class FallingBlade {
public:
    struct Region {
        Segment axis;
        int bone=0,zone=Chest;
        bool right=false,foot=false,shield=false;
    };
    struct Frame {
        Segment blade;
        Region body[24]{};
        int count=0,sequence=0,level=0;
        float time=0;
    };
    void reset(){valid=false;}
    bool sample(const Frame& frame,float seconds,Contact& contact){
        contact={};
        if(seconds<=0||seconds>.125f||frame.count>24||frame.count<=0||
           !std::isfinite(seconds)){
            reset();return false;
        }
        if(!valid||frame.sequence!=past.sequence||frame.level!=past.level||frame.time<=past.time){
            past=frame;
            valid=true;
            consumed=false;
            return false;
        }
        if(consumed)return false;
        if((frame.blade.a-past.blade.a).len()>1.85f||
            (frame.blade.b-past.blade.b).len()>3.05f){
            past=frame;return false;
        }
        using Sweep=FallMomentum;
        Sweep::Capsule parts[24];
        int count=0;
        for(int j=0;j<frame.count;j++){
            auto& region=frame.body[j];
            for(int k=0;k<past.count;k++){
                auto& prior=past.body[k];
                if(prior.bone!=region.bone||prior.shield!=region.shield)continue;
                auto a=prior.axis,b=region.axis;
                if((b.a-a.a).len()<=1.65f&&(b.b-a.b).len()<=1.65f){
                    const float clearance=a.radius+past.blade.radius;
                    // Ignore equipment already touching at the start of the
                    // fall. A later clean separation can admit a new strike.
                    const bool overlapping=closest(past.blade,a).dist2<=clearance*clearance;
                    parts[count++]={{a.a,a.b},{b.a,b.b},b.radius,1,unsigned(j),overlapping};
                }
                break;
            }
        }
        auto hit=Sweep::first({past.blade.a,past.blade.b},{frame.blade.a,frame.blade.b},
                              frame.blade.radius,seconds,0,parts,count).other;
        past=frame;
        if(!hit.found||hit.speed<1.16f||dot(hit.relative,hit.normal)>-.39f)return false;
        const auto& region=frame.body[hit.part];
        contact.time=cap(hit.seconds/seconds);
        contact.velocity=hit.speed;
        contact.blade=hit.along;
        contact.closing=-dot(hit.relative,hit.normal);
        contact.relative=hit.relative;
        contact.point=hit.point;
        contact.normal=hit.normal;
        contact.zone=region.zone;
        contact.bone=region.shield?-2:region.bone;
        contact.shield=region.shield;contact.foot=region.foot;contact.right=region.right;
        consumed=true;
        return true;
    }
private:
    Frame past{};
    bool valid=false,consumed=false;
};
}
