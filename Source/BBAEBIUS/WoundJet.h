#pragma once
#include "ImpactFlow.h"
#include "SplashStrand.h"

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
        unsigned serial=0,ordinal=0,chain=0,last=0,fan=0;
        float age=0,life=0,power=0,seed=0;
        V prev{},facing{},normal{},shear{};
    };
    struct Body { unsigned seen=0; Emitter ports[Slots]{}; };
    struct Link { unsigned chain=0,older=0;float end=0; };
    // Multiplayer ownership is a persistent seat, independent of the camera target.
    static constexpr int Seats=20;
    Body bodies[Seats]{};
    Flow spray;
    Link links[Flow::Capacity]{};
    unsigned chain=0,opened=0,shots=0,stops=0;
    int connections=0;
    float reach=0,peak=0;

    static float launch(const Touch& h){
        if(!h.serial||h.straw||h.zone<Chest||h.zone>Head||h.parried||h.guarded||h.measured.shield||
           !(h.depth>0&&h.depth<=1&&h.protection>=0&&h.protection<=1))return 0;
        if(h.detached)return 1;
        const bool pierce=h.action==Thrust;
        if(h.action!=Slash&&!pierce)return 0;
        // A glance leaves the existing fine spray. From there the opening
        // widens continuously, including measured cuts short of a sever.
        const float threshold=(pierce?.18f:.12f)+.12f*h.protection;
        if(h.depth<=threshold)return 0;
        const float opening=cap((h.depth-threshold)/(.89f-threshold));
        return (.24f+.76f*sqrtf(opening))*(1-.27f*h.protection)*(pierce?.91f:1.f);
    }
    static float smooth(float t){t=cap(t);return t*t*(3-2*t);}
    static float pressure(const Emitter& s,float age){
        if(!(age>=0&&age<s.life))return 0;
        const int wave=int(age/Period);
        const float t=age-Period*wave;
        const float envelope=1.f-.171f*wave;
        const float rise=wave?smooth(t/.039f):.78f+.22f*smooth(t/.026f);
        const float decay=1.f-smooth((t-.083f)/(s.detached?.255f:s.point?.155f:.213f));
        return cap(s.power*rise*decay*envelope*smooth((s.life-age)/.08f));
    }
    static V direction(const Fighter& f,const Emitter& s){
        const V outside=Flow::outside(f,s.zone,s.right);
        const V normal=Flow::fromBody(Flow::facing(f),s.normal);
        // Weight the exposed side before elevation, especially when a blade
        // crosses a shoulder from the opposite side of the body.
        V flat=mix(outside,{normal.x,normal.y,0},s.detached?.28f:.67f);
        if(flat.len()<.14f||dot(flat,outside)<.12f)flat=outside;
        // Keep the fountain outside the actor, but let the moving edge
        // carry it across the line of the strike rather than into the guard.
        const V shear=Flow::fromBody(Flow::facing(f),s.shear);
        const V tangent=flat.unit().right();
        return (flat.unit()+tangent*(dot(tangent,shear)*.96f)).unit();
    }
    static V velocity(const Emitter& s,V flat,V motion,float t,float q){
        const float side=.125f*sinf(s.seed+21*t)+.065f*sinf(45*t-s.seed)+.035f*cosf(83*t);
        const float slope=s.zone==Head?.97f:s.zone==Leg?.91f:s.zone==Chest?.95f:1.f;
        const float lift=(s.detached?6.38f:5.82f)*slope*q-.21f+.19f*cosf(29*t+s.seed);
        const float out=(s.zone==Head&&s.detached?1.15f:2.72f)*q+.44f;
        return (flat+flat.right()*side)*out+motion+Up*lift;
    }
    void release(int id,Emitter& s,V origin,V flat,V motion,float t,float delay,float floor,float water){
        const float q=pressure(s,t);
        if(!(q>.12f)){s.last=0;return;}
        if(!s.last){s.chain=++chain;++shots;s.fan=0;}
        const V v=velocity(s,flat,motion,t,q);
        const float width=(.006f+.023f*q)*(s.point?.83f:1.f)*(.97f+.24f*sinf(t*83+s.seed));
        auto emit=[&](V speed,float radius,int stream){
            const float tail=stream<0?.042f:.017f;
            if(!spray.drop(id,origin,speed,floor,radius,tail))return;
            const unsigned k=(spray.emitted-1)%Flow::Capacity;
            auto& a=spray.arcs[k];
            links[k]={};
            if(stream>=0){
                unsigned& last=stream==0?s.last:s.fan;
                // Each ribbon pinches at its own changing distance. Do not
                // connect sheared drops across a break in the pulse.
                const float phase=sinf((stream?83.f:61.f)*t+s.seed+2.7f*stream);
                const float stop=stream?.104f+.040f*phase:.079f+.036f*phase+.059f*q;
                links[k]={s.chain,last,stop};
                last=spray.emitted;
            }
            spray.advance(a,delay,water);
        };
        emit(v,width,0);
        const float phase=s.seed+2.39996323f*s.ordinal;
        const float lateral=sinf(phase),rise=cosf(phase);
        const float energy=(.81f+1.32f*q);
        const V left=flat.right()*lateral;
        const V up=(Up*.83f-flat*.57f)*rise;
        const V wing=flat.right();
        if(q>.34f){
            const float curl=sinf(s.seed+37*t);
            const V slow=motion+(v-motion)*(.78f+.10f*curl);
            emit(slow+wing*((.42f+.32f*curl)*energy)+flat*.29f,
                 width*(.60f+.12f*rise),1);
            // Sample the opposite rim at half rate. The shorter
            // ligaments have broken free, so no link to the previous one.
            if(q>.53f&&(s.ordinal&1u)==0u)emit(motion+(v-motion)*(.87f-.13f*curl)-
                           wing*((.65f+.18f*cosf(49*t))*energy)+Up*.19f,width*.54f,-1);
        }else s.fan=0;
        // Schedule the detached beads in simulation time. Leave room
        // for three overlapping waves before the earlier one lands.
        if(s.ordinal%3u!=1u)emit(v+(left+up)*energy,width*(.49f+.13f*rise),-1);
    }
    template<class Locate>
    void begin(int id,const Fighter& f,const Touch& h,float floor,float water,Locate& locate){
        const float power=launch(h);
        if(!(power>0))return;
        auto& actor=bodies[id];
        Emitter* dst=&actor.ports[0];
        for(auto& candidate:actor.ports){
            if(candidate.life>0&&candidate.zone==h.zone&&candidate.right==h.right){
                dst=&candidate;
                if(!h.detached&&candidate.detached)return;
                break;
            }
            if(candidate.life-candidate.age<dst->life-dst->age)dst=&candidate;
        }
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
        if(measured&&Flow::finitePoint(h.measured.relative)&&h.measured.relative.len()>.1f)
            next.shear=Flow::toBody(next.facing,h.measured.relative.unit());
        next.life=h.detached?(h.finalBlow?1.32f:2.40f):
            power>.86f?1.39f:power>.62f?.86f:.32f;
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
        if(f.hp<=0)s.life=fminf(s.life,s.age+(s.detached?.94f:s.power>.62f?.76f:.3f));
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
    template<int Count,class Locate>
    void field(const Game& game,float dt,float floor,const Fighter* const (&roster)[Count],Locate&& locate){
        static_assert(Count<=Seats);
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
        for(int id=0;id<Count;++id){
            const auto* who=roster[id];
            auto& actor=bodies[id];
            if(!who){if(actor.seen)actor=Body{};continue;}
            auto anchor=[&](const Fighter& f,const Emitter& e){return locate(id,f,e);};
            for(auto& s:actor.ports)follow(id,*who,s,dt,floor,water,anchor);
            if(who->touchSerial-actor.seen>Fighter::TouchCount)actor.seen=who->touchSerial-Fighter::TouchCount;
            while(actor.seen!=who->touchSerial){
                const auto& h=who->touch(++actor.seen);
                if(h.serial==actor.seen)begin(id,*who,h,floor,water,anchor);
            }
        }
    }
    template<class Locate>
    void step(const Game& game,float dt,float floor,Locate&& locate){
        const Fighter* roster[Flow::Actors]{&game.a};
        for(int i=1;i<Flow::Actors;++i)roster[i]=game.bySlot(i-1);
        field(game,dt,floor,roster,[&](int,const Fighter& f,const Emitter& e){return locate(f,e);});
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
        const float mid=.5f*(r0+r1)*(1-.50f*stretch-.29f*phase);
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
                const V v=p+n*(r*(1.f-.23f*s[k]*s[k]+.09f*sinf(5.f*k+35.f*phase)));
                ring[k]={v,normal,shade(k==1?0xe23026u:k==5?0x640a12u:0xaf0b18u,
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
    // A thinning tongue breaks into beads. Draw the larger beads with
    // tapered tails on their own trajectories. Tails detach from the
    // source and shorten at the apex. The landing still belongs to Arc.
    static bool ligament(Mesh& mesh,const Arc& a,float separation,unsigned seed){
        if(a.age<separation*.63f||a.age>.55f||a.width<.006f||a.age>=a.land)return false;
        const V velocity=a.speed-Up*(a.age*9.81f);
        const float speed=velocity.len();
        if(!(speed>.73f))return false;
        const float phase=2.39996f*float(seed%257);
        const float split=smooth((a.age-separation*.63f)/.059f);
        const float tail=cap((.022f+.009f*sinf(phase))*split*cap(1-(a.age-.18f)/.37f),0,.036f);
        if(speed*tail<.012f)return false;
        const V axis=velocity.unit();
        const V across=Flow::sideOf(axis),out=cross(axis,across);
        const V bent=across*(.003f*sinf(phase+11*a.age));
        const float r=a.width*(.40f+.13f*cosf(phase));
        if(a.point(a.age-tail).z<a.floor+r+.01f)return false;
        const V centre=a.point(a.age);
        const V waist=a.point(a.age-tail*.38f)+bent;
        const V end=a.point(a.age-tail)-bent;
        const V around[]={across,out,across*(-1),out*(-1)};
        for(int i=0;i<4;++i){
            const V u=around[i],v=around[(i+1)%4];
            const auto d=shade(a.tint,i==0?1.29f:i==2?.66f:.95f);
            const auto tip=[&](){mesh.put(end,axis*(-1),d);};
            const auto low=[&](V radial){mesh.put(waist+radial*(r*.45f),radial,d);};
            const auto high=[&](V radial){mesh.put(centre+radial*r,radial,d);};
            tip();low(v);low(u);
            low(u);low(v);high(v);
            low(u);high(v);high(u);
        }
        return true;
    }
    void draw(Mesh& mesh,float archivedAbove=10.f){
        connections=0;reach=peak=0;
        if(!spray.emitted)return;
        const int first=mesh.size;
        spray.draw(mesh,archivedAbove);
        SplashStrand::draw(mesh,spray);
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
        int strands=0;
        for(unsigned i=0;i<Flow::Capacity&&i<spray.emitted;++i){
            const auto k=(spray.emitted-1-i)%Flow::Capacity;
            const auto& a=spray.arcs[k];
            const auto& link=links[k];
            if(!(a.width>0))continue;
            if(strands<64&&ligament(mesh,a,link.chain?link.end:.073f,spray.emitted-1-i))++strands;
            if(!link.chain)continue;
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
