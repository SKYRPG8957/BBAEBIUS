#pragma once
#include "ActionTravel.h"

namespace Sand {
// The same source drives the render pose, attack motion and the foot contacts.
// Positions are in metres here, except for the component-space pose in cm.
struct CombatStep {
    using A=ActionTravel;
    using Point=A::Point;
    using Hit=A::Contact;
    using Phase=A::Phase;
    struct Pose {
        float duck=0,slide=0,jump=0,land=0;
        bool right=false;
        float cower=0;
        // Fold uses the existing planted crouch. Knees soften first, then the
        // pelvis settles back onto the heels. Keep a small breath in the hold.
        void fold(float sink,float age){
            duck=sink;
            const float breath=sink>0?std::sin(2.2f*age):0.f;
            cower=sink*sink*(1.f-.06f*breath*breath);
        }
        float bend()const{return duck+land;}
        float drop()const{return 32.f*duck+53.f*slide+15.f*land+22.f*cower;}
        float back()const{return -9.f*duck-12.f*slide-4.f*land-8.f*cower;}
        float lean()const{return .26f*duck+.19f*slide+.14f*land+.23f*cower;}
        float lift(int foot)const{return jump*(foot==int(right)?25.f:12.f);}
        float reach(int foot)const{
            return slide*(foot==int(right)?52.f:-10.f)+jump*(foot==int(right)?16.f:-13.f);
        }
    };
    struct Sweep {
        Point from,to;
        Hit hit{};
        void stop(float t,Point n){
            if(t>=0&&t<hit.fraction){hit.fraction=t;hit.normal=n;}
        }
        // Endpoints already include the body's clearance from a railing.
        void wall(Point inside,float extent){
            const float start=extent+from.dot(inside),change=(to-from).dot(inside);
            if(change<0)stop(std::fmax(0.f,start)/-change,inside);
        }
        // Keep the swept centre either inside the ring or outside a body.
        // A pre-existing overlap must always permit separating movement.
        void circle(Point center,float radius,bool ring=false){
            Point r=from-center,d=to-from;r.z=d.z=0;
            const float a=d.dot(d),b=r.dot(d),c=r.dot(r)-radius*radius;
            if(a<1.e-12f)return;
            const float k=b*b-a*c;
            if(k<0)return;
            float t;
            if(ring){
                if(c>=0&&b>=0)t=0;
                else t=(-b+std::sqrt(k))/a;
            }else{
                if(b>=0)return;
                t=c<=0?0:(-b-std::sqrt(k))/a;
            }
            if(t>=0&&t<hit.fraction){
                Point n=r+d*t;
                stop(t,n*((ring?-1.f:1.f)/std::fmax(.0001f,n.planar())));
            }
        }
    };
    A action{};
    Phase phase=Phase::Free;
    Pose pose{};
    float height=0,raw=0,duck=0;
    bool lead=false,landed=false;
    int abrasions=0;
    static float saturate(float f){return std::fmin(1.f,std::fmax(0.f,f));}
    static float ease(float f){const float t=saturate(f);return t*t*(3-2*t);}
    bool sliding()const{return phase==Phase::Slide;}
    bool airborne()const{return phase==Phase::Air;}
    bool busy()const{return phase!=Phase::Free;}
    bool low()const{return sliding()||pose.slide>.26f||pose.duck>.32f;}
    template<class World>
    A::Step advance(A::Input input,float dt,float floor,bool crouch,World&& world){
        input.position.z=floor+height;
        auto out=action.tick(input,dt,world);
        phase=out.phase;
        if(out.started){lead=input.rightLead;landed=false;}
        if(out.landed)landed=true;
        if(out.scrape>0)++abrasions;
        height=airborne()?std::fmax(0.f,out.position.z-floor):0;
        const bool available=input.enabled&&input.alive&&!input.mounted&&input.leftFoot&&input.rightFoot;
        const bool hold=crouch&&available&&!airborne()&&!sliding();
        const float d=std::isfinite(dt)?std::fmax(0.f,std::fmin(dt,.1f)):0;
        duck=available?saturate(duck+(hold?d/.18f:-d/.16f)):0;
        raw=out.low;
        pose.cower=0;
        pose.right=lead;
        pose.slide=landed||!available?0:ease(raw);
        pose.land=landed&&available?ease(raw/.42f):0;
        pose.jump=available?ease(height/.48f):0;
        pose.duck=ease(duck)*(1-pose.slide)*(1-pose.land)*(1-pose.jump);
        return out;
    }
};
} // namespace Sand
