#pragma once
#include "Scene.h"
#include <cmath>

namespace Sand {

// Visual-only droplets, independent of damage, input and combat random numbers.
struct ContactDrops {
    struct Stain { V position,side;float age=0,life=0,radius=0,water=0; };
    Stain marks[96]{};
    int cursor=0;
    float previous=-1;
    unsigned bout=0;
    // CP01 only tags the side of detached limbs. Remember the last bleeding
    // cut per roster slot so later unrelated hits cannot move an open cut.
    struct Outlet { float intensity=0; int zone=Chest; bool right=false; };
    static constexpr int Owners=10; // hero, five rivals, four allies
    Outlet outlets[Owners]{};

    static bool rightSocket(Outlet& outlet,const Particle& drop,const Fighter& f){
        if(f.severed || f.rightArmLost || f.legLost || f.ankle || f.bothLegsLost)
            return drop.rightSide;
        const bool newCut=f.bleed>=11 && f.lastZone==drop.hitZone && f.trauma.kind==InjuryKind::Cut;
        if(newCut || outlet.intensity!=f.bleed || outlet.zone!=drop.hitZone){
            outlet={f.bleed,drop.hitZone,f.lastZone==drop.hitZone && f.lastSide==1};
        }
        return drop.rightSide || outlet.right;
    }

    void place(Particle& drop,V socket,const Fighter& f,float floor,float water=0){
        drop.dripOwner=0;
        if(drop.life<=0 || !std::isfinite(socket.len()) || !std::isfinite(floor)){
            drop.life=0;
            return;
        }
        socket.z=fmaxf(socket.z,floor+.003f);
        drop.p=socket;
        drop.v=drop.v+f.stride*(f.speed*.56f);
        drop.size=.0045f+.002f*cap(f.bleed*.125f);
        const float dz=fmaxf(0,socket.z-floor);
        const float time=(drop.v.z+sqrtf(drop.v.z*drop.v.z+20*dz))*.1f;
        V hit=socket+drop.v*time;
        hit.z=floor+.003f;
        V side=drop.v;side.z=0;
        if(side.len()<.02f)side=f.face;
        if(side.len()<.02f)side={1,0,0};
        // Sample moisture once. Wet patches spread farther and wash out sooner.
        water=cap(water);
        const float radius=(.009f+.011f*cap(f.bleed*.125f))*(1+.45f*water);
        marks[cursor]={hit,side.unit(),-time,12-6*water,radius,water};
        cursor=(cursor+1)%96;
    }
    template<class Anchor>
    void align(Game& g,float dt,float floor,Anchor position){
        if(g.boutId!=bout || g.roundTime<previous){
            // GCC 13 rejects braced assignment to this array aggregate.
            ContactDrops fresh;
            *this=fresh;
        }
        bout=g.boutId;
        previous=g.roundTime;
        dt=fmaxf(0,dt);
        for(auto& m:marks)if(m.life>0){
            m.age+=dt;
            const float onGround=cap(m.age,0,dt);
            m.life=fmaxf(0,m.life-onGround*(1+3*g.climate.rain));
        }
        for(auto& d:g.dust){
            if(!d.dripOwner)continue;
            const int owner=d.dripOwner;
            const Fighter* source=owner==1?&g.a:
                (owner>=2 && owner<=Owners ? g.bySlot(owner-2) : nullptr);
            if(!source || source->hp<=0 ||
               d.life<=0 || d.hitZone<Chest || d.hitZone>Head){
                d.dripOwner=0;
                d.life=0;
                continue;
            }
            const V socket=position(*source,d.hitZone,rightSocket(outlets[owner-1],d,*source));
            place(d,socket,*source,floor,g.climate.water);
        }
    }
    void frame(Game& g,V hero,V rival,float dt,float floor){
        align(g,dt,floor,[&](const Fighter& f,int,bool){return &f==&g.a?hero:rival;});
    }
    // Spend the two capped cones' 90 vertices on one closed, rounded drop.
    // A dust slot stays with its particle until replacement. Size and tint
    // stay stable as the camera or socket moves and consume no game RNG.
    static void droplet(Mesh& mesh,const Particle& p,unsigned slot){
        const unsigned key=(slot+1u)*2654435769u;
        const float variation=float(key>>24)/255.f;
        // The rounded sides fill more of the outline than the old cones.
        // Trim the larger drops, retaining the reach of fine spray.
        const float nominal=.63f*p.size*cap(p.life*7);
        const float trim=cap((nominal-.002f)/.003f)*(.03f+.14f*variation);
        const float radius=nominal*(1.f-trim);
        const float speed=p.v.len();
        if(!(radius>0)||!std::isfinite(speed)||!std::isfinite(radius))return;
        const float stretch=1.f+.44f*cap((speed-.55f)/4.9f);
        const V axis=speed>.0001f?p.v.unit():Up;
        const V side=axis.right();
        const V x=side.len()>.0001f?side.unit():cross(axis,V{1,0,0}).unit();
        const V y=cross(axis,x);
        const V center=p.p-axis*(radius*(stretch-1.f));
        const Tint tint=shade(0xa42025,.86f+.14f*float((key>>16)&255u)/255.f);

        // Offset the equator half a sector. Adjacent triangles reuse the
        // exact same normals, from the gradient of the ellipsoid.
        constexpr int N=5;
        constexpr float co[N]={1,.309017f,-.809017f,-.809017f,.309017f};
        constexpr float sn[N]={0,.951057f,.587785f,-.587785f,-.951057f};
        Vertex lower[N],belt[N],upper[N];
        auto point=[&](V radial,float height){
            const V n=(radial+axis*(height/stretch)).unit();
            return Vertex{center+(radial+axis*(height*stretch))*radius,n,tint};
        };
        const Vertex tail=point({},-1),nose=point({},1);
        for(int i=0;i<N;++i){
            const int j=(i+1)%N;
            const V spoke=x*co[i]+y*sn[i];
            lower[i]=point(spoke*.841665f,-.54f);
            belt[i]=point((spoke+x*co[j]+y*sn[j])*.618034f,0);
            upper[i]=point(spoke*.841665f,.54f);
        }
        auto tri=[&](const Vertex& a,const Vertex& b,const Vertex& c){
            mesh.put(a.p,a.n,a.color);mesh.put(b.p,b.n,b.color);mesh.put(c.p,c.n,c.color);
        };
        for(int i=0;i<N;++i){
            const int j=(i+1)%N;
            tri(tail,lower[j],lower[i]);
            tri(lower[i],lower[j],belt[i]);
            tri(lower[j],belt[j],belt[i]);
            tri(belt[i],belt[j],upper[j]);
            tri(belt[i],upper[j],upper[i]);
            tri(upper[i],upper[j],nose);
        }
    }
    void draw(Mesh& mesh,const Game& game)const{
        mesh.size=0;
        unsigned slot=0;
        for(const auto& p:game.dust){
            if(p.type==1&&p.life>0)droplet(mesh,p,slot);
            ++slot;
        }
        for(const auto& m:marks){
            if(m.life<=0||m.age<0)continue;
            const float size=m.radius*cap(m.age*12)*cap(m.life*.66f);
            const V x=m.side*size*1.31f,y=m.side.right()*size;
            V prev=m.position+x;
            for(int i=1;i<=9;++i){
                const float a=i*Tau/9;
                V next=m.position+(x*cosf(a)+y*sinf(a))*(1+.09f*sinf(3*a));
                mesh.tri(m.position,prev,next,m.age<.35f+m.water?0x941c1c:0x601b16);
                prev=next;
            }
        }
        if(!mesh.size)mesh.tri({},{},{},0);
    }
};
} // namespace Sand
