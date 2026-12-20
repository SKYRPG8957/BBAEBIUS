#pragma once
#include "SandRelief.h"
#include <cmath>
#include <vector>

// Local shoe coordinates in cm. X points towards the toes, Y to the right.
// These visual contacts never mutate the combat simulation or its random stream.
namespace Sand::Footing {
inline float clamp(float x,float lo=0,float hi=1){return x<lo?lo:x>hi?hi:x;}
inline float smooth(float x){x=clamp(x);return x*x*(3-2*x);}
inline float follow(float x,float goal,float rate,float dt){
    return x+(goal-x)*(1-std::exp(-rate*dt));
}
struct Stone {
    float x=0,y=0,c=1,s=0,rx=1,ry=1,top=0;
    float height(float px,float py)const{
        const float dx=px-x,dy=py-y;
        const float u=(dx*c+dy*s)/rx,v=(dy*c-dx*s)/ry;
        const float h=1-u*u-v*v;
        return h>0?top*h*(2-h):0;
    }
};

// Copy a small immutable neighbourhood to the animation worker, never a world pointer.
struct Patch {
    static constexpr int Limit=12;
    Stone stones[Limit]{};
    int count=0;
    bool shaped=false;
    float sand(float x,float y)const{return shaped?Harena::bed(x,y):0.f;}
    // Pebbles protrude from the sand. A stone elsewhere in this neighbourhood
    // must not turn the entire dune into a hard contact on the other shoe.
    float stone(float x,float y)const{
        float high=0;
        for(int i=0;i<count;++i)high=std::fmax(high,stones[i].height(x,y));
        return high;
    }
    float height(float x,float y)const{return sand(x,y)+stone(x,y);}
};
class Terrain {
    static constexpr int Width=164;
    static constexpr float Cell=150;
    struct Entry {Stone stone;int prev;};
    std::vector<int> heads=std::vector<int>(Width*Width,-1);
    std::vector<Entry> entries;
    bool shaped=false;
    static int tile(float x){return int(std::floor(clamp(x/Cell+Width/2,0,float(Width-1))));}
public:
    void shapeSand(){shaped=true;}
    float sand(float x,float y)const{return shaped?Harena::bed(x,y):0.f;}
    void add(const Stone& stone){
        if(!(stone.rx>0&&stone.ry>0&&stone.top>0))return;
        const int where=tile(stone.y)*Width+tile(stone.x);
        entries.push_back({stone,heads[where]});
        heads[where]=int(entries.size())-1;
    }
    Patch nearby(float x,float y)const{
        Patch out;out.shaped=shaped;
        float distance[Patch::Limit]{};
        constexpr float reach=135;
        for(int j=tile(y-reach);j<=tile(y+reach);++j){
            for(int i=tile(x-reach);i<=tile(x+reach);++i){
                for(int k=heads[j*Width+i];k>=0;k=entries[k].prev){
                    const Stone& p=entries[k].stone;
                    const float dx=p.x-x,dy=p.y-y,d2=dx*dx+dy*dy;
                    if(d2>reach*reach)continue;
                    int n=out.count;
                    if(n<Patch::Limit)++out.count;
                    else if(d2>=distance[--n])continue;
                    while(n>0&&d2<distance[n-1]){
                        out.stones[n]=out.stones[n-1];
                        distance[n]=distance[n-1];--n;
                    }
                    out.stones[n]=p;distance[n]=d2;
                }
            }
        }
        return out;
    }
};

struct Sole {
    static constexpr int Rows=29,Cols=13,Size=Rows*Cols;
    static constexpr float MaxDent=.64f;
    // Rounded heel, narrowed arch, broader forefoot and turned-up toe.
    static float x(int row){return 23.5f*row/(Rows-1)-5.85f;}
    static float width(int row){
        float u=float(row)/(Rows-1);
        return (4.11f+.43f*smooth(3*u)+.87f*smooth((u-.32f)*3))
            *(.18f+.82f*std::sqrt(clamp(std::fmin(u*6,(1-u)*4.9f))));
    }
    static float y(int row,int col,float outside=1){
        const float lateral=1.87f*smooth((x(row)-.2f)/6);
        return outside*lateral+width(row)*(2.f*col/(Cols-1)-1);
    }
    static float curve(float x){
        return .29f*smooth((-x-4)/2)+.14f*smooth(1-std::fabs(x-3)/5)+.64f*smooth((x-13)/5);
    }
    // Positive displacement moves only the loaded underside inwards.
    static float dent(float terrain,float soleHeight,float load){
        if(!(terrain>0))return 0;
        return clamp(terrain-soleHeight,0,MaxDent)*clamp(load);
    }
    static float dentAt(const Patch& patch,float x,float y,float soleHeight,float load){
        const float top=patch.stone(x,y);
        if(!(top>0))return 0;
        // Both operands are relative to the local sand surface. Never bend
        // the tread further than the exposed height, even along a bank.
        return dent(top,std::fmax(0.f,soleHeight-patch.sand(x,y)),load);
    }
};
struct Contact {
    float x=0,y=0,z=0; // bottom beneath the ankle, relative to the current floor
    float c=1,s=0,rise=0,bank=0; // horizontal heading and animated sole slopes
    float outside=1;
    float ground(const Patch& patch,float along,float across,float& stone)const{
        const float px=x+c*along-s*across,py=y+s*along+c*across;
        stone=patch.stone(px,py);
        return patch.sand(px,py)+stone;
    }
    float height(float along,float across)const{
        return z+along*rise+across*bank+Sole::curve(along);
    }
};

struct Foot {
    float load=0,lift=0,roll=0,pitch=0,dx=0,dy=0;
    float plantX=0,plantY=0;
    bool planted=false;
    void step(const Contact& foot,const Patch& patch,float dt){
        if(!(dt>0))return;
        if(dt>.15f)*this={};
        float gap=1000,high=0,side=0,along=0;
        // Sense the heel and ball separately so a toe-off retains its authored rotation.
        for(int i=0;i<Sole::Rows;i+=2)for(int j=0;j<Sole::Cols;j+=2){
            const float u=Sole::x(i),v=Sole::y(i,j,foot.outside);
            float stone;
            const float floor=foot.ground(patch,u,v,stone);
            const float d=foot.height(u,v)-floor;
            gap=std::fmin(gap,d);
            const float pressure=std::fmin(std::fmax(floor,stone),-d);
            if(pressure>high){high=pressure;side=v;along=u;}
        }
        const float weight=smooth((4.5f-gap)/4.f);
        load=follow(load,weight,weight>load?42.f:32.f,dt);
        // Pin the support point in world space. Release before a pivot or a long stride
        // could pull the knee straight, and fade the remaining correction on toe-off.
        if(!planted&&gap<1.25f){
            plantX=foot.x;plantY=foot.y;planted=true;
        }
        float x=plantX-foot.x,y=plantY-foot.y;
        const float drift=std::sqrt(x*x+y*y);
        if(gap>3.4f)planted=false;
        if(planted&&drift>8){
            plantX=foot.x+x*8/drift;plantY=foot.y+y*8/drift;
        }
        const float limit=planted?weight*clamp(6/std::fmax(6.f,drift)):0;
        dx=follow(dx,x*limit,32,dt);dy=follow(dy,y*limit,32,dt);
        roll=follow(roll,clamp(side*.015f*high,-.115f,.115f)*weight,32,dt);
        pitch=follow(pitch,clamp((along-5)*.0035f*high,-.075f,.075f)*weight,32,dt);
        // Resolve ankle height after rotation. On flat sand the tread stays rigid.
        float required=-gap;
        if(patch.count||std::fabs(roll)+std::fabs(pitch)>.0001f){
            required=-1000;
            for(int i=0;i<Sole::Rows;i+=2)for(int j=0;j<Sole::Cols;j+=2){
                const float u=Sole::x(i),v=Sole::y(i,j,foot.outside);
                float stone;
                const float floor=foot.ground(patch,u,v,stone);
                const float flex=std::fmin(Sole::MaxDent,stone*.42f);
                required=std::fmax(required,floor-flex-foot.height(u,v)-roll*v-pitch*u);
            }
        }
        const float up=clamp(required,-2.2f,high>4?12.f:4.f)*weight;
        lift=follow(lift,up,up>lift?55.f:29.f,dt);
    }
};

// Damped response to an impact at the left (-1) or right (+1) shoulder.
// Impact speed is normal closing speed in m/s, not the full running speed.
struct Balance {
    float side=0,twist=0,back=0,step=0;
    float sideVelocity=0,twistVelocity=0,backVelocity=0,stepVelocity=0;
    float cooldown=0;
    bool touching=false;
    bool hit(float shoulder,float inward,float rearward,float speed){
        if(shoulder==0||!(speed>.65f)||touching||cooldown>0)return false;
        const float strength=clamp((speed-.65f)/5.2f);
        sideVelocity+=strength*(3.8f*clamp(inward,-1,1)-(1.45f+2.1f*clamp(rearward))*shoulder);
        twistVelocity+=strength*shoulder*(1.65f+4.8f*clamp(rearward,-1,1));
        backVelocity+=strength*3.65f*clamp(rearward,-1,1);
        stepVelocity+=strength*(112*clamp(inward,-1,1)-(60+56*clamp(rearward))*shoulder);
        cooldown=.20f;touching=true;
        return true;
    }
    static void spring(float& value,float& velocity,float omega,float dt){
        // Exact underdamped solution. The overshoot is the recovering counter-motion.
        const float rate=omega*.68f,w=omega*std::sqrt(1-.68f*.68f);
        const float fade=std::exp(-rate*dt),c=std::cos(w*dt),s=std::sin(w*dt)/w;
        const float start=value;
        value=fade*(start*c+(velocity+rate*start)*s);
        velocity=fade*(velocity*c-(rate*velocity+omega*omega*start)*s);
    }
    void advance(float dt,bool contact){
        if(!(dt>0))return;
        if(!contact)touching=false;
        cooldown=std::fmax(0.f,cooldown-dt);
        spring(side,sideVelocity,12,dt);spring(twist,twistVelocity,15,dt);
        spring(back,backVelocity,13,dt);spring(step,stepVelocity,8,dt);
    }
};
} // namespace Sand::Footing
