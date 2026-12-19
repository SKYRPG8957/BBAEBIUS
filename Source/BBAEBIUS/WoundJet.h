#pragma once
#include "ImpactFlow.h"

namespace Sand {
// A short-lived column of liquid and its detached spray. A sample is born
// on the live wound. Once released its frame of reference is the arena.
struct WoundJet {
    using Flow=ImpactFlow;
    using Arc=Flow::Arc;
    using Touch=Fighter::Touch;
    static constexpr int Slots=2,Hz=90,Sides=7,MaxLinks=72;
    static constexpr float Period=.54f;
    struct Emitter {
        int zone=Chest;
        bool right=false,detached=false,point=false;
        unsigned serial=0,ordinal=0,chain=0,last=0;
        float age=0,life=0,power=0,seed=0;
        V prev{},facing{},normal{};
    };
    struct Body { unsigned seen=0; Emitter ports[Slots]{}; };
    struct Link { unsigned chain=0,older=0;float end=0; };
    Body bodies[Flow::Actors]{};
    Flow spray;
    Link links[Flow::Capacity]{};
    unsigned chain=0,opened=0,shots=0,stops=0;
    int connections=0;
    float reach=0,peak=0;

    static float launch(const Touch& h){
        if(!h.serial||h.zone<Chest||h.zone>Head||h.parried||h.guarded||h.measured.shield||
           !(h.depth>0&&h.depth<=1&&h.protection>=0&&h.protection<=1))return 0;
        if(h.detached)return 1;
        const bool pierce=h.action==Thrust;
        if((h.action!=Slash&&!pierce)||h.depth<=(pierce?.62f:.56f))return 0;
        const float energy=cap((h.depth-.56f)/.44f);
        return (.42f+.5f*energy)*(1.f-.44f*h.protection)*(pierce?.74f:1.f);
    }
    static float smooth(float t){t=cap(t);return t*t*(3-2*t);}
    static float pressure(const Emitter& s,float age){
        if(!(age>=0&&age<s.life))return 0;
        const int wave=int(age/Period);
        const float t=age-Period*wave;
        const float envelope=1.f-.171f*wave;
        const float rise=wave?smooth(t/.039f):.78f+.22f*smooth(t/.026f);
        const float decay=1.f-smooth((t-.068f)/(s.detached?.21f:s.point?.083f:.145f));
        return cap(s.power*rise*decay*envelope*smooth((s.life-age)/.08f));
    }
    static V direction(const Fighter& f,const Emitter& s){
        const V outside=Flow::outside(f,s.zone,s.right);
        const V normal=Flow::fromBody(Flow::facing(f),s.normal);
        // Weight the exposed side before elevation, especially when a blade
        // crosses a shoulder from the opposite side of the body.
        V flat=mix(outside,{normal.x,normal.y,0},s.detached?.28f:.67f);
        if(flat.len()<.14f||dot(flat,outside)<.12f)flat=outside;
        return flat.unit();
    }
    static V velocity(const Emitter& s,V flat,V motion,float t,float q){
        const float side=.115f*sinf(s.seed+24*t)+.057f*sinf(46*t-s.seed);
        const float slope=s.zone==Head?1.08f:s.zone==Leg?.72f:s.zone==Chest?.79f:1.f;
        const float lift=(s.detached?5.18f:4.3f)*slope*q-.19f+.14f*cosf(29*t+s.seed);
        const float out=(s.zone==Head&&s.detached?.95f:2.61f)*q+.57f;
        return (flat+flat.right()*side)*out+motion+Up*lift;
    }
    void release(int id,Emitter& s,V origin,V flat,V motion,float t,float delay,float floor,float water){
        const float q=pressure(s,t);
        if(!(q>.12f)){s.last=0;return;}
        if(!s.last){s.chain=++chain;++shots;}
        const V v=velocity(s,flat,motion,t,q);
        const float width=(.0065f+.017f*q)*(s.point?.66f:1.f)*(.93f+.105f*sinf(t*83+s.seed));
        auto emit=[&](V speed,float radius,bool main){
            if(!spray.drop(id,origin,speed,floor,radius,.017f))return;
            const unsigned k=(spray.emitted-1)%Flow::Capacity;
            links[k]=main?Link{s.chain,s.last,.121f+.043f*sinf(42*t+s.seed)+.031f*q}:Link{};
            if(main)s.last=spray.emitted;
            auto& a=spray.arcs[k];
            spray.advance(a,delay,water);
        };
        emit(v,width,true);
        // A sheared rim supplies short, oblique companions. The deterministic
        // phase is tied to discharge, not to render frames or combat RNG.
        const float phase=s.seed+2.39996323f*s.ordinal;
        const float lateral=sinf(phase),rise=cosf(phase);
        const float energy=(.61f+.84f*q);
        const V left=flat.right()*lateral;
        const V up=(Up*.83f-flat*.57f)*rise;
        emit(v+(left+up)*energy,width*(.28f+.078f*rise),false);
        if((s.ordinal&1u)==0u&&q>.39f)
            emit((v-motion)*.73f+motion-(left+up)*(.56f*energy),width*.38f,false);
    }
    template<class Locate>
    void begin(int id,const Fighter& f,const Touch& h,float floor,float water,Locate& locate){
        const float power=launch(h);
        auto& actor=bodies[id];
        Emitter* dst=&actor.ports[0];
        for(auto& candidate:actor.ports){
            if(candidate.life>0&&candidate.zone==h.zone&&candidate.right==h.right){
                dst=&candidate;
                if(h.detached)candidate=Emitter{};
                else if(candidate.detached)return;
                break;
            }
            if(candidate.life-candidate.age<dst->life-dst->age)dst=&candidate;
        }
        if(!(power>0))return;
        Emitter next{};
        next.zone=h.zone;next.right=h.right;next.detached=h.detached;
        next.serial=h.serial;next.point=h.action==Thrust&&!h.detached;
        next.prev=locate(f,next);
        if(!Flow::finitePoint(next.prev)||next.prev.z<floor+.012f)return;
        next.power=power;
        next.facing=Flow::facing(f);
        const V outer=Flow::outside(f,h.zone,h.right);
        const bool measured=h.measured.valid()&&Flow::finitePoint(h.measured.normal)&&h.measured.normal.len()>.5f;
        next.normal=Flow::toBody(next.facing,measured?h.measured.normal.unit():outer);
        next.life=h.detached?(h.finalBlow?1.32f:2.40f):power>.76f?.78f:.24f;
        next.seed=.678f*id+.293f*float(h.serial%41)+.96f*h.zone;
        *dst=next;
        release(id,*dst,next.prev,direction(f,*dst),Flow::carry(f),0,0,floor,water);
        dst->ordinal=1;
        ++opened;
    }
    template<class Locate>
    void follow(int id,const Fighter& f,Emitter& s,float dt,float floor,float water,Locate& locate){
        if(!(s.life>0&&dt>0))return;
        if(!s.detached&&!Game::fallPartPresent(f,s.zone,s.right,false)){s=Emitter{};return;}
        V now=locate(f,s);
        if(!Flow::finitePoint(now)||now.z<floor+.012f){s=Emitter{};return;}
        const auto face=Flow::facing(f);
        if((now-s.prev).len()>.18f||dot(face,s.facing)<.80f){
            s.prev=now;s.last=0;++stops;
        }
        if(f.hp<=0)s.life=fminf(s.life,s.age+(s.detached?.91f:.24f));
        const float end=s.age+dt;
        const auto flat=direction(f,s);
        const auto motion=Flow::carry(f);
        while(float(s.ordinal)/Hz<=end+.000001f&&float(s.ordinal)/Hz<s.life){
            const float t=float(s.ordinal)/Hz;
            const float offset=cap((t-s.age)/dt);
            release(id,s,mix(s.prev,now,offset),flat,motion,t,fmaxf(0,end-t),floor,water);
            ++s.ordinal;
        }
        s.age=end;s.prev=now;s.facing=face;
        if(end>=s.life)s=Emitter{};
    }
    template<class Locate>
    void step(const Game& game,float dt,float floor,Locate&& locate){
        if(!std::isfinite(dt)||dt<0||!std::isfinite(floor))return;
        if(game.boutId!=spray.bout||game.roundTime+.00001f<spray.clock){
            *this=WoundJet{};
            spray.bout=game.boutId;
        }
        spray.clock=game.roundTime;
        dt=fminf(.25f,dt);
        const float water=cap(game.climate.water);
        for(auto& stain:spray.marks)if(stain.width>0){
            stain.age+=dt*(1+.94f*cap(game.climate.rain));
            if(stain.age>=11-4*stain.wet)stain.width=0;
        }
        for(auto& a:spray.arcs)if(a.width>0)spray.advance(a,dt,water);
        for(int id=0;id<Flow::Actors;++id){
            const auto* who=id?game.bySlot(id-1):&game.a;
            auto& actor=bodies[id];
            if(!who){if(actor.seen)actor=Body{};continue;}
            for(auto& s:actor.ports)follow(id,*who,s,dt,floor,water,locate);
            if(who->touchSerial-actor.seen>Fighter::TouchCount)actor.seen=who->touchSerial-Fighter::TouchCount;
            while(actor.seen!=who->touchSerial){
                const auto& h=who->touch(++actor.seen);
                if(h.serial==actor.seen)begin(id,*who,h,floor,water,locate);
            }
        }
    }
    bool connect(Mesh& mesh,V a,V b,float r0,float r1,float floor,float phase){
        const V span=b-a;
        const float length=span.len();
        if(!(length>.004f&&length<.14f&&r0>.0004f&&r1>.0004f&&
            a.z>floor+r0+.001f&&b.z>floor+r1+.001f)||connections>=MaxLinks)return false;
        const V axis=span*(1.f/length);
        V left=Flow::sideOf(axis);
        const V right=cross(axis,left);
        constexpr float c[Sides]={1,.62349f,-.22252f,-.90097f,-.90097f,-.22252f,.62349f};
        constexpr float s[Sides]={0,.781831f,.974928f,.433884f,-.433884f,-.974928f,-.781831f};
        // Surface tension pulls the sheet into narrower ligaments. Stop
        // bridging as the older particles spread or the wound turns away.
        const float stretch=cap((length-.029f)/.085f);
        const float mid=.5f*(r0+r1)*(1-.45f*stretch-.14f*phase);
        const float radii[3]={r0,mid,r1};
        Vertex last[Sides]{};
        for(int i=0;i<3;++i){
            const V p=mix(a,b,.5f*i);
            const float r=radii[i];
            const float tilt=cap((radii[i?i-1:0]-radii[i<2?i+1:2])/length,-.7f,.7f);
            Vertex ring[Sides];
            for(int k=0;k<Sides;++k){
                const V n=(left*c[k]+right*s[k]);
                const V normal=(n+axis*tilt).unit();
                const V v=p+n*(r*(1.f-.13f*s[k]*s[k]));
                ring[k]={v,normal,shade(k==1?0xf03229u:k==5?0x880819u:0xc80e1cu,
                                          .98f+.14f*normal.z-.09f*phase)};
            }
            auto push=[&](const Vertex& v){mesh.put(v.p,v.n,v.color);};
            if(i)for(int j=0;j<Sides;++j){
                const int n=(j+1)%Sides;
                push(last[j]);push(last[n]);push(ring[n]);
                push(last[j]);push(ring[n]);push(ring[j]);
            }
            for(int j=0;j<Sides;++j)last[j]=ring[j];
        }
        ++connections;
        return true;
    }
    static float radius(const Arc& a,float limit){
        return a.width*(.96f-.61f*smooth(a.age/limit));
    }
    void draw(Mesh& mesh){
        connections=0;reach=peak=0;
        if(!spray.emitted)return;
        const int first=mesh.size;
        spray.draw(mesh);
        // Very small wet marks use Mesh::tri. Its epsilon leaves their
        // initially sub-centimetre horizontal faces with short normals.
        // Keep their lighting consistent with neighbouring pools.
        for(int i=first;i<mesh.size;++i){
            auto& n=mesh.data[i].n;
            if(n.x==0.f&&n.y==0.f&&n.z>0.f&&n.z<1.f)n=Up;
        }
        for(auto& actor:bodies)for(auto& port:actor.ports)if(port.last){
            const auto k=(port.last-1)%Flow::Capacity;
            const auto& tip=spray.arcs[k];const auto& link=links[k];
            if(tip.width>0&&port.chain==link.chain&&tip.age<.018f)
                connect(mesh,port.prev,tip.point(tip.age),tip.width*.83f,radius(tip,link.end),tip.floor,0);
        }
        for(unsigned i=0;i<Flow::Capacity&&i<spray.emitted;++i){
            const auto k=(spray.emitted-1-i)%Flow::Capacity;
            const auto& a=spray.arcs[k];
            const auto& link=links[k];
            if(!(a.width>0)||!link.chain)continue;
            const auto p=a.point(a.age);
            peak=fmaxf(peak,p.z-a.origin.z);
            if(!link.older||a.age>=link.end)continue;
            const auto j=(link.older-1)%Flow::Capacity;
            const auto& b=spray.arcs[j];const auto& prior=links[j];
            if(!(b.width>0&&b.age>=a.age&&b.age<prior.end&&prior.chain==link.chain&&
                 b.age-a.age<.016f&&a.owner==b.owner))continue;
            if(connect(mesh,p,b.point(b.age),radius(a,link.end),radius(b,prior.end),
                       a.floor,cap(a.age/link.end)))reach=fmaxf(reach,(p-a.origin).len());
        }
    }
};
} // namespace Sand
