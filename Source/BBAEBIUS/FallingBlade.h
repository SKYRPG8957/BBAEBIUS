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
        unsigned bout=0;
        // Additional sections of a curved sica, or the outer trident prongs.
        Segment extra[2]{};
        int extras=0;
        Segment edge(int i)const{return i?extra[i-1]:blade;}
    };
    // Local metres in the hand component's frame. Match primaryGear,
    // secondaryGear and Arms.h, including the sica bend and trident forks.
    static void weapon(Frame& frame,School kit,bool mace,bool hammer=false){
        frame.extras=0;
        if(kit==School::Thraex){
            frame.blade={Up*.12f,Up*.4644f,.041f};
            frame.extra[0]={frame.blade.b,{0,.065f,.7022f},.041f};
            frame.extra[1]={frame.extra[0].b,{0,.26f,.94f},.026f};
            frame.extras=2;
        }else if(kit==School::Retiarius){
            frame.blade={Up*1.39f,Up*1.794f,.019f};
            for(int i=0;i<2;++i){
                const float side=i?1.f:-1.f;
                frame.extra[i]={{0,side*.117f,1.46f},{0,side*.135f,1.72f},.016f};
            }
            frame.extras=2;
        }else if(kit==School::Hoplomachus)frame.blade={Up*1.42f,Up*1.88f,.042f};
        else if(kit==School::Open&&mace){
            frame.blade={Up*.69f,Up*.94f,.097f};
            if(hammer){
                frame.extra[0]={{0,-.155f,.84f},{0,.164f,.84f},.055f};
                frame.extras=1;
            }
        }else if(kit==School::Slinger)frame.blade={};
        else frame.blade={Up*.115f,Up*1.14f,.033f};
    }
    // The exposed haft can catch a raised board, but it is never a cutting
    // edge. Keep it out of both injury sweeps and the loose-weapon sweep.
    static Segment haft(School kit,bool mace){
        if(kit==School::Open&&mace)return {Up*.113f,Up*.69f,.023f};
        if(kit==School::Hoplomachus||kit==School::Retiarius)
            return {Up*.146f,Up*(kit==School::Hoplomachus?1.42f:1.39f),.019f};
        return {};
    }
    static Segment guard(School kit,int strip){
        if(!usesShield(kit))return {};
        const float u=(strip-4)*.25f;
        if(kit==School::Murmillo||kit==School::Secutor){
            const bool heavy=kit==School::Murmillo;
            const float w=heavy?.33f:.295f,r=heavy?.046f:.042f;
            const float x=(heavy?.56f:.49f)-r,y=u*(w-r),z=.144f-.114f*sq(y/w);
            return {{-x,y,z},{x,y,z},r};
        }
        const float rim=kit==School::Open?.35f:.252f;
        const float r=.123f*rim,y=.856f*rim*u,x=sqrtf(sq(rim-r)-sq(y));
        const float z=.113f-.047f*sq(u);
        return {{-x,y,z},{x,y,z},r};
    }
    void reset(){valid=false;}
    bool sample(const Frame& frame,float seconds,Contact& contact){
        contact={};
        if(!(seconds>0&&seconds<=.125f)||frame.count>24||frame.count<=0||
           frame.extras<0||frame.extras>2||!std::isfinite(frame.time)){
            reset();return false;
        }
        const bool fresh=frame.sequence!=past.sequence||frame.level!=past.level||frame.bout!=past.bout;
        if(fresh)consumed=false;
        if(consumed)return false;
        if(!valid||fresh||frame.time<=past.time||frame.extras!=past.extras){
            past=frame;
            valid=true;
            return false;
        }
        for(int i=0;i<=frame.extras;i++){
            const Segment a=past.edge(i),b=frame.edge(i);
            if((b.a-a.a).len()>1.85f||(b.b-a.b).len()>3.05f){
                past=frame;return false;
            }
        }
        for(int j=0;j<frame.count;j++){
            const auto& region=frame.body[j];
            for(int k=0;k<past.count;k++){
                const auto& prior=past.body[k];
                if(prior.bone!=region.bone||prior.shield!=region.shield)continue;
                const auto a=prior.axis,b=region.axis;
                if((b.a-a.a).len()<=1.65f&&(b.b-a.b).len()<=1.65f){
                    // Test each capsule separately. A shallow graze of a hand
                    // must not hide a later valid hit in this same frame.
                    for(int i=0;i<=frame.extras;i++)
                        consider(past.edge(i),frame.edge(i),a,region,seconds,contact);
                }
                break;
            }
        }
        past=frame;
        consumed=contact.valid();
        return consumed;
    }
private:
    static void consider(Segment before,Segment blade,Segment prior,const Region& region,
                         float dt,Contact& best){
        const float clearance=prior.radius+before.radius;
        // A blade already resting on a body cannot register as a fresh strike.
        if(closest(before,prior).dist2<=clearance*clearance)return;
        using Sweep=FallMomentum;
        const auto& axis=region.axis;
        const Sweep::Capsule part={{prior.a,prior.b},{axis.a,axis.b},axis.radius,1,0};
        const auto hit=Sweep::first({before.a,before.b},{blade.a,blade.b},blade.radius,dt,0,&part,1).other;
        if(!hit.found||hit.speed<1.16f)return;
        const float t=cap(hit.seconds/dt);
        if(best.valid()){
            const bool tie=fabsf(t-best.time)*dt<=.000001f;
            if(!tie&&t>best.time)return;
            if(tie&&(region.shield==best.shield?region.bone>=best.bone:!region.shield))return;
        }
        // F2 supplies the surface point and velocity. Recover the original
        // handoff's normal and position along the *rotating* blade at TOI.
        const auto body=axis.blend(prior,t);
        const V line=body.b-body.a;
        const float v=cap(dot(hit.point-body.a,line)/fmaxf(.0000001f,dot(line,line)));
        const V normal=(hit.point-body.at(v)).unit();
        const float closing=-dot(hit.relative,normal);
        if(!(closing>=.39f))return;
        const V grip=mix(before.a,blade.a,t);
        const float length=(before.b-before.a).len()*(1-t)+(blade.b-blade.a).len()*t;
        best.time=t;
        best.velocity=hit.speed;
        best.blade=cap((hit.point+normal*blade.radius-grip).len()/fmaxf(.0001f,length));
        best.closing=closing;
        best.relative=hit.relative;
        best.point=hit.point;
        best.section(body,mix(before.b,blade.b,t)-grip);
        best.normal=normal;
        best.zone=region.zone;
        best.bone=region.shield?-2:region.bone;
        best.shield=region.shield;best.foot=region.foot;best.right=region.right;
    }
    Frame past{};
    bool valid=false,consumed=false;
};
}
