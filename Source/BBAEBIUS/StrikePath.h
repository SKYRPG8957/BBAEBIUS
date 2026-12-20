#pragma once
#include "FallingBlade.h"
#include <cmath>

namespace Sand {
// Game-thread adapter for two evaluated EdgeRig samples, in world metres.
// One instance per attacker. No target selector or range-based fallback.
class StrikePath {
public:
    enum class Kind { None, LowSweep, SideCut, Overhead, Thrust, Guard, Parry };
    struct Action {
        unsigned bout=0,swing=0,owner=0,victim=0;
        bool active=false,slide=false,air=false,thrust=false,guarding=false,parry=false;
        float power=0; // charge, 0..1
        bool pole=false; // only intact polearms can deliver a blunt body hit with the shaft
    };
    struct Frame {
        V hand{};
        FallingBlade::Frame rig{};
        Segment haft{}; // exposed grip-to-head wood, in the same evaluated pose
    };
    struct Hit {
        Contact touch{};
        V bladeVelocity{},bodyVelocity{};
        float seconds=0,angle=0,force=0; // radians from normal incidence, game weight
        Kind kind=Kind::None;
        unsigned bout=0,swing=0,owner=0,victim=0;
        int piece=-1;
        bool airborne=false,haft=false;
    };
    void reset(){*this={};}

    // Supply consecutive samples inside the active window. A miss may be
    // sampled again. The first contact (including a guard) consumes this pair.
    bool sample(const Action& a,const Frame& before,const Frame& now,float dt,Hit& out){
        out={};
        if(!a.active||a.owner==a.victim||!(dt>=1.e-6f&&dt<=.125f)||!std::isfinite(a.power)||
           !frameOK(before)||!frameOK(now)||before.rig.extras!=now.rig.extras||
           (now.hand-before.hand).len()>1.85f)return false;
        if(initialized&&(a.owner!=owner||a.bout<bout||(a.bout==bout&&a.swing<swing)))return false;
        if(!initialized||a.bout!=bout||a.swing!=swing){
            initialized=true;bout=a.bout;swing=a.swing;owner=a.owner;count=0;
        }
        for(int i=0;i<count;++i)if(touched[i]==a.victim)return false;
        if(count==MaxTargets)return false;

        const Region* previous[24]{};
        for(int j=0;j<now.rig.count;++j){
            const auto& b=now.rig.body[j];
            if(b.shield&&!a.guarding)continue;
            const auto* old=match(before,b);
            if(old&&consistent(old->axis,b.axis,1.65f))previous[j]=old;
            else if(b.shield)return false; // missing guard history could leak a body hit
        }
        // Compare the haft with the edges on the same time line. A late
        // shaft contact cannot undo an earlier hit on an exposed limb.
        const bool checkHaft=(a.guarding||a.pole)&&now.haft.radius>0&&before.haft.radius>0;
        for(int part=0;part<=now.rig.extras+int(checkHaft);part++){
            const bool haft=part>now.rig.extras;
            const int piece=haft?0:part;
            const Segment from=haft?before.haft:before.rig.edge(piece);
            const Segment to=haft?now.haft:now.rig.edge(piece);
            if(!consistent(from,to,3.05f))continue;
            const V p=from.a-before.hand,q=to.a-now.hand;
            const V r=from.b-before.hand,s=to.b-now.hand;
            if(p.len()>3||q.len()>3||r.len()>3||s.len()>3||
               fabsf((from.b-from.a).len()-(to.b-to.a).len())>.04f)continue;
            const float turn=std::fmax(angleBetween(p,q),angleBetween(r,s));
            if(turn>2.94f)continue; // ambiguous half turn or a changed weapon
            // For long shafts the sharp section starts well away from the
            // hand. Follow its rotating base, not a chord across the grip.
            const int steps=1+int(turn*std::sqrt(std::fmax(p.len(),q.len())/.008f));
            Segment start=from;
            for(int i=0;i<steps;++i){
                const float u=float(i)/steps,v=float(i+1)/steps;
                if(out.touch.valid()&&u>out.touch.time+.00001f)break;
                const V hand=mix(before.hand,now.hand,v);
                const Segment end=i+1==steps?to:
                    Segment{hand+arc(p,q,v),hand+arc(r,s,v),to.radius};
                for(int j=0;j<now.rig.count;++j){
                    const auto& b=now.rig.body[j];
                    const auto* old=previous[j];
                    if(!old||(haft&&!b.shield&&!a.pole))continue;
                    const auto first=b.axis.blend(old->axis,u),last=b.axis.blend(old->axis,v);
                    consider(a,b,first,last,start,end,piece,haft,u,v,dt,out);
                }
                start=end;
            }
        }
        if(!out.touch.valid())return false;
        touched[count++]=a.victim;
        return true;
    }

private:
    static constexpr int MaxTargets=16;
    unsigned owner=0,bout=0,swing=0,touched[MaxTargets]{};
    int count=0;
    bool initialized=false;
    using Region=FallingBlade::Region;
    static bool finite(V v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);}
    static bool frameOK(const Frame& f){
        return finite(f.hand)&&f.rig.count>0&&f.rig.count<=24&&f.rig.extras>=0&&f.rig.extras<=2;
    }
    static bool consistent(Segment a,Segment b,float maximum){
        return finite(a.a)&&finite(a.b)&&finite(b.a)&&finite(b.b)&&a.radius>0&&b.radius>0&&
            a.radius<=1&&b.radius<=1&&fabsf(a.radius-b.radius)<.0001f&&
            (b.a-a.a).len()<=maximum&&(b.b-a.b).len()<=maximum&&
            (a.b-a.a).len()<=3&&(b.b-b.a).len()<=3;
    }
    static const Region* match(const Frame& past,const Region& now){
        for(int i=0;i<past.rig.count;++i){
            const auto& old=past.rig.body[i];
            if(old.bone==now.bone&&old.zone==now.zone&&old.shield==now.shield&&
               old.right==now.right&&old.foot==now.foot)return &old;
        }
        return nullptr;
    }
    static float angleBetween(V p,V q){
        if(p.len()<.0001f||q.len()<.0001f)return 0;
        return atan2f(cross(p,q).len(),dot(p,q));
    }
    static V arc(V p,V q,float t){
        const float theta=angleBetween(p,q);
        if(theta<.001f)return mix(p,q,t);
        return (p.unit()*sinf((1-t)*theta)+q.unit()*sinf(t*theta))*
            (((1-t)*p.len()+t*q.len())/sinf(theta));
    }
    static Kind classify(const Action& a,const Contact& c,V direction,V bladeVelocity){
        if(c.shield)return a.parry?Kind::Parry:Kind::Guard;
        const V travel=bladeVelocity.unit();
        if(a.thrust&&c.blade>.65f&&dot(travel,direction)>.55f)return Kind::Thrust;
        if(travel.z<-.6f)return Kind::Overhead;
        if(a.slide&&c.zone==Leg)return Kind::LowSweep;
        return Kind::SideCut;
    }
    static void consider(const Action& a,const Region& part,Segment prior,Segment body,
                         Segment from,Segment to,int piece,bool haft,float u,float v,float dt,Hit& out){
        const float clearance=from.radius+prior.radius;
        if(!part.shield&&closest(from,prior).dist2<sq(clearance-.00002f))return;
        const float span=dt*(v-u);
        const FallMomentum::Capsule capsule={{prior.a,prior.b},{body.a,body.b},body.radius,a.victim,0};
        const auto hit=FallMomentum::first({from.a,from.b},{to.a,to.b},to.radius,span,a.owner,&capsule,1).other;
        if(!hit.found||hit.speed<.45f)return;
        const float local=cap(hit.seconds/span),time=u+(v-u)*local;
        auto& c=out.touch;
        if(c.valid()){
            const bool tie=fabsf(time-c.time)*dt<=.000001f;
            if(!tie&&time>c.time)return;
            if(tie&&(part.shield==c.shield?part.bone>=c.bone:!part.shield))return;
        }
        const Segment target=body.blend(prior,local);
        const V line=target.b-target.a;
        const float along=cap(dot(hit.point-target.a,line)/fmaxf(1.e-9f,dot(line,line)));
        const V normal=(hit.point-target.at(along)).unit();
        const float closing=-dot(hit.relative,normal);
        if(normal.len()<.99f||!(closing>.08f))return;
        const V base=mix(from.a,to.a,local);
        const V edge=arc(from.b-from.a,to.b-to.a,local);
        if(edge.len()<.001f)return;
        const V surface=target.at(along)+normal*target.radius;
        const V bodyVelocity=mix(body.a-prior.a,body.b-prior.b,along)*(1/span);
        const V bladeVelocity=hit.relative+bodyVelocity;
        if(bladeVelocity.len()<.12f)return;
        // Sliding along the handle is not a blow. Require a transverse
        // stroke, not just someone walking into an almost still shaft.
        if(haft&&!part.shield){
            const V axis=edge.unit();
            if(closing<.39f||cross(axis,bladeVelocity).len()<.72f||
               -dot(bladeVelocity,normal)<.23f)return;
        }
        c.time=time;c.point=surface;c.normal=normal;c.relative=hit.relative;
        c.velocity=hit.speed;c.closing=closing;c.section(target,edge);
        c.blade=cap(dot(hit.point+normal*to.radius-base,edge)/dot(edge,edge));
        c.zone=part.zone;c.bone=part.bone;c.foot=part.foot;c.right=part.right;c.shield=part.shield;
        out.seconds=time*dt;out.angle=acosf(cap(closing/hit.speed));
        out.force=cap(contactWeight(c)*(.42f+.58f*cap(a.power))*cap(closing/2.5f));
        out.bladeVelocity=bladeVelocity;out.bodyVelocity=bodyVelocity;
        out.kind=haft&&!c.shield?Kind::SideCut:classify(a,c,edge.unit(),bladeVelocity);
        out.owner=a.owner;out.victim=a.victim;out.bout=a.bout;out.swing=a.swing;
        out.piece=piece;out.airborne=a.air;out.haft=haft;
    }
};
} // namespace Sand
