#pragma once
#include "Duel.h"
#include "Footing.h"
#include <vector>

namespace Sand::Gravel {
// Metres and seconds. Only the near-round loose stones use this solver.
// Embedded fragments stay in Footing::Terrain. No combat RNG or hit events.
constexpr float Step=1.f/240;
struct Surface {
    const Footing::Terrain* fixed=nullptr;
    const V* posts=nullptr;
    int count=0;
    float water=0,ice=0,rim=120;
    bool bridge=false;
    bool onDeck(V p)const{
        return bridge&&p.z>DeckZ-.18f&&fabsf(p.x)<DeckX+.38f&&fabsf(p.y)<DeckY+.38f;
    }
    float support(V p,V& normal,float radius)const{
        normal=Up;
        if(onDeck(p))return DeckZ;
        if(!fixed||p.z>.26f)return 0;
        const auto patch=fixed->nearby(p.x*100,p.y*100);
        float sand=0;
        if(patch.shaped){
            sand=.01f*fixed->sand(p.x*100,p.y*100);
            const auto gradient=Harena::slope(p.x*100,p.y*100);
            normal=V{-gradient.x,-gradient.y,1}.unit();
        }
        if(!patch.count)return sand;
        const V baseNormal=normal;
        // Sample under the centre and around the footprint. A rounded stone
        // rolls over a buried edge instead of snapping to a sharp height spike.
        float height=0;
        for(int i=0;i<patch.count;++i){
            const auto& base=patch.stones[i];
            V delta={p.x-base.x*.01f,p.y-base.y*.01f,0};
            float d=delta.len(),u=delta.x*base.c+delta.y*base.s,v=delta.y*base.c-delta.x*base.s;
            float reach=d/fmaxf(.001f,100*sqrtf(sq(u/base.rx)+sq(v/base.ry)))+radius;
            float peak=base.top*.01f;
            if(d>reach)continue;
            float high=peak*(1-sq(d/reach));
            if(high>height){
                height=high;
                normal=(baseNormal+delta*fminf(2*peak/sq(reach),.88f/fmaxf(d,.001f))).unit();
            }
        }
        return sand+height;
    }
};

struct Rock {
    V p{},v{},spin{},rotation{}; // angular velocity and frame rotation vector
    float radius=.05f,quiet=0,lock=0,angle=0,impact=0,run=0;
    int kicks=0,collisions=0,lastFoot=-1;
    bool awake=false,dirty=false,grounded=true;
    bool samePlant=false;
    void separate(V toe,V heel,int foot,bool hoof=false){
        if(foot!=lastFoot||!samePlant)return;
        V d=toe-heel;
        const float t=cap(dot(p-heel,d)/fmaxf(.000001f,dot(d,d)));
        if((p-(heel+d*t)).len()>radius+(hoof?.088f:.071f))samePlant=false;
    }
    float mass()const{return 8850.f*radius*radius*radius;}
    void wake(){awake=true;dirty=true;quiet=0;}
    void bounce(V n,float restitution){
        float toward=-dot(v,n);
        if(toward>0){
            impact=fmaxf(impact,toward);
            v=v+n*((1+restitution)*toward);
        }
    }
    // Swept moving toe/heel/hoof vs the stone, including glancing misses.
    // A planted sole and a correction after a teleport must not deliver a kick.
    bool strike(V from,V to,float dt,int foot,bool hoof=false){
        if(!(dt>0&&dt<=.12f)||(foot==lastFoot&&(lock>0||samePlant)))return false;
        V motion=to-from;
        float footSpeed=motion.len()/dt;
        if(footSpeed<.22f||footSpeed>(hoof?40.f:24.f))return false;
        float extent=radius+(hoof?.069f:.046f);
        V d=from-p,rel=motion-v*dt;
        float b=dot(d,rel),a=dot(rel,rel),c=dot(d,d)-sq(extent);
        if(a<1.e-9f||b>=0||b*b<a*c)return false;
        float enter=fmaxf(0,(-b-sqrtf(fmaxf(0,b*b-a*c)))/a);
        if(enter>1)return false;
        V n=(d+rel*enter).unit()*(-1);
        V planar={n.x,n.y,0};
        if(planar.len()<.08f)return false;
        float close=dot(rel,n)/dt;
        if(close<.22f)return false;
        // A descending sole pushes the stone out to the side. A rising toe
        // can lift it. Heavier stones receive less speed for the same impulse.
        float effective=hoof?10.f:2.55f;
        float dv=fminf(hoof?10.4f:6.4f,close*(hoof?.95f:.87f)*effective/(effective+mass()));
        if(dv<.1f)return false;
        V axis=planar.unit();
        V impulse=axis*(dv*fmaxf(.43f,planar.len()))+Up*(dv*cap(.08f+.58f*n.z,0,.42f));
        v=v+impulse;
        spin=spin+cross(Up,impulse)*(.38f/radius)+Up*(dot(rel,axis.right())*.12f/(dt*radius));
        ++kicks;lastFoot=foot;samePlant=true;lock=.105f;
        impact=fmaxf(impact,dv);wake();return true;
    }
    void contact(Rock& other){
        const float span=radius+other.radius;
        V d=other.p-p;
        float d2=dot(d,d);
        if(d2>=span*span)return;
        float dist=sqrtf(d2);
        V n=dist>.00001f?d*(1/dist):V{1,0,0};
        float w=other.mass()/(mass()+other.mass());
        V gap=n*(span-dist+.00001f);
        p=p-gap*w;other.p=other.p+gap*(1-w);
        dirty=other.dirty=true;
        float incoming=dot(v-other.v,n);
        if(incoming<=0)return;
        V push=n*(incoming*1.39f);
        v=v-push*w;other.v=other.v+push*(1-w);
        if(incoming>.045f){
            other.wake();wake();++collisions;++other.collisions;
            impact=fmaxf(impact,incoming);
        }else if(!other.awake)other.v={};
    }
    void step(const Surface& terrain){
        float wet=cap(terrain.water),ice=cap(terrain.ice);
        bool wood=terrain.onDeck(p);
        V old=p;
        lock=fmaxf(0,lock-Step);
        v.z-=9.81f*Step;
        p=p+v*Step;
        V up;
        float floor=terrain.support(p,up,radius);
        grounded=p.z<=floor+radius+.00005f;
        if(grounded){
            p.z=floor+radius;
            float approach=fmaxf(0,-dot(v,up));
            bounce(up,approach>.58f?(wood?.39f:.19f)-wet*.07f+ice*.1f:0);
            // Coulomb friction at the contact patch. I = 2/5 m r^2 for the
            // rounded collision body. Transition from sliding to pure rolling.
            V slip=v-up*dot(v,up)-cross(spin,up)*radius;
            float friction=(wood?.49f:.74f)*(1-.27f*wet)*(1-.81f*ice);
            V drag=slip*(-fminf(2.f/7,approach*friction/fmaxf(.00001f,slip.len())));
            v=v+drag;
            spin=spin-cross(up,drag)*(2.5f/radius);
            // Sand deforms under a rolling stone. Ice and the raised timber
            // deck let it travel further. Wet, heavy sand dissipates more.
            float loss=(wood?.97f:2.05f+.77f*wet)*(1-.78f*ice);
            float slow=cap(loss*Step/fmaxf(.0001f,fmaxf(v.len(),spin.len()*radius)));
            v=v*(1-slow);spin=spin*(1-slow);
            spin=spin-up*(dot(spin,up)*.028f);
        }
        V planar={p.x,p.y,0};
        if(planar.len()>terrain.rim-radius){
            V inward=planar.unit()*(-1);
            p=p+inward*(planar.len()-terrain.rim+radius);
            bounce(inward,.27f);
        }
        if(wood&&p.z<DeckZ+.9f&&fabsf(p.y)>DeckY+.20f-radius){
            float side=p.y<0?-1.f:1.f;
            p.y=side*(DeckY+.20f-radius);
            bounce({0,-side,0},.36f);
        }
        for(int i=0;i<terrain.count;++i){
            const auto& post=terrain.posts[i];
            V offset={p.x-post.x,p.y-post.y,0};
            float r=radius+.066f;
            if(p.z>post.z+radius||dot(offset,offset)>=sq(r))continue;
            V normal=offset.len()>.0001f?offset.unit():V{1,0,0};
            p=p+normal*(r-offset.len());
            bounce(normal,.28f);
        }
        run+=(p-old).len();
        angle+=spin.len()*Step;
        rotation=rotation+spin*Step;
        dirty=true;
        if(grounded&&v.len()<.047f&&spin.len()*radius<.043f)quiet+=Step;
        else quiet=0;
        if(quiet>.145f){v={};spin={};awake=false;lock=0;}
    }
};

struct Field {
    std::vector<Rock> stones;
    float time=0;
    int add(V p,float radius){
        Rock stone;
        stone.p=p;stone.radius=cap(radius,.026f,.095f);
        stones.push_back(stone);
        return int(stones.size())-1;
    }
    void advance(float dt,const Surface& ground){
        time+=cap(dt,0,.12f);
        while(time+.0000001f>=Step){
            time-=Step;
            for(auto& rock:stones)if(rock.awake)rock.step(ground);
            for(std::size_t j=0;j<stones.size();++j)if(stones[j].awake){
                for(std::size_t k=0;k<stones.size();++k){
                    if(j==k||(k<j&&stones[k].awake))continue;
                    stones[j].contact(stones[k]);
                }
            }
        }
    }
    // Feed current contacts back to the next animation evaluation. Moving
    // stones can leave the support patch before the next foot plant.
    void support(Footing::Patch& patch,V feet)const{
        for(const auto& s:stones){
            V d=s.p-feet;
            if(dot(d,d)>1.25f||!s.grounded||s.v.len()>1.55f||d.z<0||d.z>.23f)continue;
            const float r=s.radius*100,x=100*s.p.x,y=100*s.p.y;
            // A loose body's centre already includes its support elevation.
            // The patch adds the sand surface once for all contact samples.
            const float top=100*(d.z+s.radius)-patch.sand(x,y);
            if(!(top>0))continue;
            int pos=patch.count<Footing::Patch::Limit?patch.count++:Footing::Patch::Limit-1;
            patch.stones[pos]={x,y,1,0,r,r,top};
        }
    }
};
} // namespace Sand::Gravel
