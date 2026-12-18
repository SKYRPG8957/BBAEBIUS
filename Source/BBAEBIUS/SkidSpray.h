#pragma once
#include "Scene.h"
#include "SandWake.h"

namespace Sand {
// Presentation only. Actual displacement sets the mass swept up. A cycling
// animation on a stationary body cannot keep throwing sand at an obstacle.
struct SkidSpray {
    static constexpr int Bodies=10,Capacity=192;
    struct Grain {
        V at{},v{};
        Tint shade=0;
        float radius=0;
        int kind=0;
    };
    struct Sole {
        SandWake soil{};
        V previous{};
        bool seen=false;
    };
    struct Trail {
        V root{};
        Sole feet[2]{};
        bool seen=false;
    };
    Trail lanes[Bodies]{};
    Grain grain[Capacity]{};
    unsigned round=0,seed=7459u,emitted[4]{};
    int slot=0,active=0;
    float dt=0;
    static bool safe(V p){return std::isfinite(dot(p,p))&&dot(p,p)<1.e6f;}
    float random(){seed=1664525u*seed+1013904223u;return float(seed>>8)*(1.f/16777216.f);}
    void reset(unsigned bout){*this=SkidSpray{};round=bout;seed^=bout;}
    void begin(unsigned bout,float seconds,bool bridge){
        if(bridge||round!=bout||!std::isfinite(seconds)||seconds>.15f)reset(bout);
        dt=!bridge&&seconds>0&&seconds<=.15f?seconds:0;
        if(!dt)return;
        for(auto& lane:lanes){
            if(!lane.seen)lane={};
            lane.seen=false;
        }
        if(!active)return;
        for(auto& g:grain)if(g.radius>0){
            g.at=g.at+g.v*dt-Up*(4.905f*dt*dt);
            g.v.z-=9.81f*dt;
            if(g.at.z<=g.radius){g.radius=0;--active;}
        }
    }
    void emit(int kind,V from,V base,V travel,float offset){
        const Tint colour[]={0xcf9454,0x61391d,0xd5dbdf,0x98afbe};
        const float radius[]={.0076f,.0125f,.0088f,.0065f};
        const int count=kind==SandWake::Dust?6:4;
        for(int i=0;i<count;++i){
            auto& g=grain[slot];slot=(slot+1)%Capacity;
            if(!g.radius)++active;
            ++emitted[kind];g.kind=kind;
            const float fan=(2*random()-1)+offset;
            const auto side=travel.right();
            g.shade=Sand::shade(colour[kind],.66f+.61f*random());
            g.radius=radius[kind]*(.54f+.71f*random());
            // The front of a dragging sole displaces a low outward fan.
            // Mud breaks into fewer clumps and loses height sooner.
            g.at=from+side*(.027f*fan)+travel*(.025f+.034f*random());
            g.at.z=g.radius+.005f;
            g.v=base*(.64f+.61f*random())+side*(fan*(.39f+.68f*random()))+
                travel*(.91f*(random()-.44f));
        }
    }
    void sample(int id,V root,const V (&sole)[2],const float (&load)[2],const Climate& sky,
                float weight,float distance){
        if(!dt||id<0||id>=Bodies)return;
        auto& lane=lanes[id];
        if(lane.seen)return;
        if(!safe(root)||!(weight>.05f&&weight<=1)||!std::isfinite(distance)){
            lane={};return;
        }
        const auto delta=root-lane.root;
        const bool same=lane.feet[0].seen||lane.feet[1].seen;
        lane.root=root;lane.seen=true;
        const float span=sqrtf(delta.x*delta.x+delta.y*delta.y);
        const V travel=V{delta.x,delta.y,0}.unit();
        for(int i=0;i<2;++i){
            auto& foot=lane.feet[i];
            const V p=sole[i];
            if(!safe(p)||p.z<-.035f||p.z>.054f||!(load[i]>.15f)||
               (p-root).len()>1.35f){foot={};continue;}
            const auto old=foot.previous;
            foot.previous=p;
            if(!foot.seen||!same){foot.seen=true;continue;}
            if(span<.025f*dt||span>dt*8.f||(p-old).len()>.42f){
                foot.soil.reset();continue;
            }
            const auto spray=foot.soil.step(dt,{travel*(span/dt),Up,
                cap(load[i]*1.42f)*weight,sky.water,sky.snow,sky.ice,distance,false});
            for(int k=0;k<4;++k){
                const auto& batch=spray.material[k];
                for(int j=0;j<batch.count;++j)
                    emit(k,mix(old,p,(j+.5f)/batch.count),batch.velocity,travel,i?.52f:-.52f);
            }
        }
    }
    void append(Mesh& mesh)const{
        if(!active)return;
        for(const auto& g:grain)if(g.radius>0){
            const float r=g.radius;
            const V across=V{g.v.y,-g.v.x,0}.unit()*r;
            const V along=across.right()*(-1.24f);
            const V a=g.at+across-Up*(.48f*r),b=g.at-across-Up*(.59f*r);
            const V c=g.at+along-Up*(.76f*r),d=g.at-along*.4f+Up*r;
            auto face=[&](V p,V q,V t){
                // These are millimetre facets. Form their normal in cm so
                // the near-zero cutoff for world-metre vectors cannot dim it.
                const auto n=cross((q-p)*100,(t-p)*100).unit();
                mesh.put(p,n,g.shade);mesh.put(q,n,g.shade);mesh.put(t,n,g.shade);
            };
            face(c,a,d);face(b,c,d);face(a,b,d);face(b,a,c);
        }
    }
};
} // namespace Sand
