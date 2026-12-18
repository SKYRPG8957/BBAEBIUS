#pragma once
#include "Scene.h"

namespace Sand {

// Visual-only droplets, independent of damage, input and combat random numbers.
struct ContactDrops {
    struct Stain { V position,side;float age=0,life=0,radius=0; };
    Stain marks[96]{};
    int cursor=0;
    float previous=-1;
    void place(Particle& drop,V socket,const Fighter& f,float floor){
        drop.dripOwner=0;
        if(drop.life<=0)return;
        drop.p=socket;
        drop.v=drop.v+f.stride*(f.speed*.56f);
        drop.size=.0045f+.002f*cap(f.bleed*.125f);
        const float dz=fmaxf(0,socket.z-floor);
        const float time=(drop.v.z+sqrtf(drop.v.z*drop.v.z+20*dz))*.1f;
        V hit=socket+drop.v*time;
        hit.z=floor+.003f;
        V side=drop.v;side.z=0;
        if(side.len()<.02f)side=f.face;
        marks[cursor]={hit,side.unit(),-time,12,.009f+.011f*cap(f.bleed*.125f)};
        cursor=(cursor+1)%96;
    }
    void frame(Game& g,V hero,V rival,float dt,float floor){
        if(g.roundTime<previous)*this={};
        previous=g.roundTime;
        for(auto& m:marks)if(m.life>0){
            m.age+=dt;
            if(m.age>=0)m.life=fmaxf(0,m.life-dt*(1+3*g.climate.rain));
        }
        for(auto& d:g.dust){
            if(d.dripOwner==1)place(d,hero,g.a,floor);
            else if(d.dripOwner==2)place(d,rival,g.b,floor);
        }
    }
    void draw(Mesh& mesh,const Game& game)const{
        mesh.size=0;
        for(const auto& p:game.dust){
            if(p.type!=1||p.life<=0)continue;
            const V axis=p.v.len()>.01f?p.v.unit():Up;
            const float radius=p.size*cap(p.life*7)*.63f;
            const float length=radius*(1+cap(p.v.len()*.16f)*2);
            mesh.rod(p.p-axis*length,p.p,0,radius,0x73151b,5,{1,0,0});
            mesh.rod(p.p,p.p+axis*radius,radius,0,0x9a2421,5,{1,0,0});
        }
        for(const auto& m:marks){
            if(m.life<=0||m.age<0)continue;
            const float size=m.radius*cap(m.age*12)*cap(m.life*.66f);
            const V x=m.side*size*1.31f,y=m.side.right()*size;
            V prev=m.position+x;
            for(int i=1;i<=9;++i){
                const float a=i*Tau/9;
                V next=m.position+(x*cosf(a)+y*sinf(a))*(1+.09f*sinf(3*a));
                mesh.tri(m.position,prev,next,m.age<.35f?0x941c1c:0x601b16);
                prev=next;
            }
        }
        if(!mesh.size)mesh.tri({},{},{},0);
    }
};
} // namespace Sand
