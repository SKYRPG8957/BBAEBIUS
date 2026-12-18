#pragma once
#include "Scene.h"
#include <cmath>

namespace Sand {

// A view of resolved contacts. The original ContactDrops owns slow drips.
// No gameplay RNG, callbacks into combat, per-frame emit loops or camera lock.
struct ImpactFlow {
    static constexpr int Actors=10, Capacity=224, MaxMarks=96, Streams=4;
    struct Arc {
        V origin{},speed{};
        float age=0,floor=0,land=0,width=0,tail=0;
        unsigned tint=0;
        int owner=0;
        V point(float t)const{return origin+speed*t-Up*(4.905f*t*t);}
    };
    struct Spot {
        V point{},along{};
        float age=0,width=0,wet=0;
    };
    struct Source {
        int zone=Chest;
        bool right=false,detached=false;
        V prev{},normal{},tangent{},offset{};
        float age=0,life=0,pressure=0,next=0;
        unsigned index=0;
    };
    struct Body {
        unsigned seen=0;
        Source streams[Streams]{};
    };
    Body roster[Actors]{};
    Arc arcs[Capacity]{};
    Spot marks[MaxMarks]{};
    unsigned bout=0,events=0,emitted=0,landed=0;
    float clock=-1;
    Dice local{70921u};
    static bool finitePoint(V p){return std::isfinite(p.len())&&p.len()<10000;}
    static V sideOf(V axis){
        return cross(axis,fabsf(axis.z)<.92f?Up:V{1,0,0}).unit();
    }
    static V fromBody(V axis,V localDir){
        return axis*localDir.x+axis.right()*localDir.y+Up*localDir.z;
    }
    static V toBody(V axis,V worldDir){
        return {dot(worldDir,axis),dot(worldDir,axis.right()),worldDir.z};
    }
    static V facing(const Fighter& f){
        V d={f.face.x,f.face.y,0};
        return d.len()>.01f?d.unit():V{1,0,0};
    }
    static V outside(const Fighter& f,int zone,bool right){
        const V look=facing(f);
        const float sign=right?1.f:-1.f;
        const float lateral=zone==Arm?.93f:zone==Leg?.62f:.13f;
        return (look*(zone==Arm?.34f:.9f)+look.right()*(lateral*sign)).unit();
    }
    void drop(int id,V start,V velocity,float floor,float width,float tail,float delay=0){
        if(!finitePoint(start)||!finitePoint(velocity)||!std::isfinite(floor)||width<=0)return;
        start.z=fmaxf(floor+.008f,start.z);
        const float h=start.z-floor;
        const float land=(velocity.z+sqrtf(sq(velocity.z)+19.62f*h))/9.81f;
        const auto hue=local.roll()<.24f?0xaf101a:local.roll()<.57f?0x850715:0x5c0612;
        arcs[(emitted++)%Capacity]={start,velocity,-delay,floor,land,width,tail,unsigned(hue),id};
    }
    void advance(Arc& a,float dt,float water){
        if(a.width<=0)return;
        a.age+=dt;
        if(a.age<a.land)return;
        if(a.width>=.0048f){
            V end=a.point(a.land);
            end.z=a.floor+.004f;
            V smear={a.speed.x,a.speed.y,0};
            if(smear.len()<.01f)smear={1,0,0};
            marks[landed++%MaxMarks]={end,smear.unit(),a.age-a.land,
                a.width*(1.55f+.28f*cap(a.speed.len(),0,5))*(1+.36f*water),water};
        }
        a.width=0;
    }
    static Source& source(Body& owner,int zone,bool right){
        Source* oldest=&owner.streams[0];
        for(auto& s:owner.streams){
            if(s.life>0&&s.zone==zone&&s.right==right)return s;
            if(s.life-s.age<oldest->life-oldest->age)oldest=&s;
        }
        return *oldest;
    }
    static V carry(const Fighter& f){return f.stride*cap(f.speed*.53f,0,3.5f);}
    void strike(int id,const Fighter& f,const Fighter::Touch& hit,V pivot,float floor){
        if(hit.guarded||!(hit.depth>0)||!finitePoint(pivot)||
           (hit.action!=Slash&&hit.action!=Thrust&&!hit.detached))return;
        const Contact& edge=hit.measured;
        const bool trace=edge.valid()&&!edge.shield&&finitePoint(edge.point)&&
            finitePoint(edge.normal)&&finitePoint(edge.relative)&&edge.normal.len()>.5f&&
            (edge.point-pivot).len()<(hit.detached?.24f:.67f);
        const V face=facing(f);
        const V outer=outside(f,hit.zone,hit.right);
        const bool thrust=hit.action==Thrust;
        const V normal=trace?edge.normal.unit():outer;
        V skim=trace?edge.relative-normal*dot(edge.relative,normal):hit.incoming;
        skim=skim-normal*dot(skim,normal);
        if(skim.len()<.05f)skim=sideOf(normal)*(hit.right?-1.f:1.f);
        const V tangent=skim.unit();
        const float rim=hit.detached?.012f:hit.zone==Arm?.046f:hit.zone==Leg?.055f:.012f;
        const V start=trace?edge.point:pivot+normal*rim;
        const float entry=trace?cap(-dot(edge.relative,normal)/7.f):hit.load;
        const float load=hit.detached?1:cap(hit.depth*(.71f+.29f*entry)*(1-.31f*hit.protection));
        const float pace=(1.4f+load*3.05f)*(thrust?.69f:1.f);
        const V spread=cross(normal,tangent).unit();
        const int count=hit.detached?34:4+int((thrust?11:20)*load);
        ++events;
        for(int i=0;i<count;++i){
            // A few coherent strands, then faster, thinner satellites.
            const bool jet=i<(hit.detached?6:thrust?1:3);
            const float fan=(local.roll()-.5f)*(jet?.51f:1.48f);
            const V outward=normal*(.69f+.43f*local.roll());
            V path=outward+tangent*((thrust?.11f:.66f)+fan)+spread*((local.roll()-.5f)*.69f);
            const float scale=jet?.88f+.25f*local.roll():.46f+.92f*local.roll();
            const V v=carry(f)+path.unit()*(pace*scale)+Up*(.14f+local.roll()*(jet?.87f:1.52f));
            const float w=(jet?.007f+.0058f*load:.0033f+.0055f*local.roll())*(.68f+.32f*load);
            drop(id,start,v,floor,w,jet?.049f+.029f*local.roll():.006f+.016f*local.roll(),
                 i==0?0:local.roll()*(jet?.032f:.078f));
        }
        if(!hit.detached&&(thrust||load<.39f))return;
        auto& s=source(roster[id],hit.zone,hit.right);
        s={};
        s.zone=hit.zone;s.right=hit.right;s.detached=hit.detached;
        s.prev=start;s.pressure=load;s.normal=toBody(face,normal);
        s.tangent=toBody(face,tangent);
        // Large forearm sweeps cannot be followed by a static world offset.
        // Reattach the stream to the current socket as the blade goes past.
        s.offset=toBody(face,(start-pivot).len()<.16f?start-pivot:outer*rim);
        s.life=hit.detached?(hit.finalBlow?1.32f:3.08f):.16f+.26f*load;
        s.next=.014f;
    }
    template<class Anchor>
    void follow(int id,const Fighter& f,Source& s,float dt,float floor,Anchor& locate,float water){
        if(s.life<=0||dt<=0)return;
        V pivot=locate(f,s.zone,s.right);
        if(!finitePoint(pivot)){s={};return;}
        const V face=facing(f);
        const V now=pivot+fromBody(face,s.offset);
        const V normal=fromBody(face,s.normal);
        const V tangent=fromBody(face,s.tangent);
        if((now-s.prev).len()>1.4f)s.prev=now;
        if(f.hp<=0)s.life=fminf(s.life,s.age+.52f);
        const float end=s.age+dt;
        while(s.next<s.life&&s.next<=end+.000001f){
            float t=s.next;
            V at=mix(s.prev,now,cap((t-s.age)/dt));
            float fade=cap(1-t/s.life);
            float pulse=cap(1-fmodf(t,.54f)/.183f);
            pulse=pulse*pulse;
            float level=fade*(s.detached?.25f+.75f*pulse:.58f*s.pressure);
            V out=normal+tangent*(.137f*sinf(13*t)+.12f*local.roll())+
                  (s.detached?outside(f,s.zone,s.right)*.54f:V{});
            V v=out.unit()*(.32f+3.12f*level)+carry(f)+Up*(-.45f+.94f*level);
            float width=(.0046f+.0066f*level)*(.76f+.4f*local.roll());
            drop(id,at,v,floor,width,.023f+level*.019f);
            advance(arcs[(emitted-1)%Capacity],fmaxf(0,end-t),water);
            s.next+=.0175f+.048f*(1-level)*(1-level);
            ++s.index;
        }
        s.prev=now;s.age=end;
        if(end>=s.life)s={};
    }
    template<class Anchor>
    void step(const Game& g,float dt,float floor,Anchor&& locate){
        if(!std::isfinite(dt)||!std::isfinite(floor)||dt<0)return;
        if(g.boutId!=bout||g.roundTime+.00001f<clock){
            ImpactFlow reset;
            *this=reset;
            bout=g.boutId;
        }
        clock=g.roundTime;
        const float water=cap(g.climate.water);
        // Flight is analytic. The previous emission interval is bounded, even
        // after a debugger pause, so the effect cannot allocate a catch-up burst.
        dt=fminf(dt,.25f);
        for(auto& m:marks)if(m.width>0){
            m.age+=dt*(1+.94f*cap(g.climate.rain));
            if(m.age>=11-4*m.wet)m.width=0;
        }
        for(auto& a:arcs)advance(a,dt,water);
        for(int id=0;id<Actors;++id){
            const Fighter* p=id==0?&g.a:g.bySlot(id-1);
            auto& body=roster[id];
            if(!p){body={};continue;}
            const Fighter& f=*p;
            for(auto& stream:body.streams)follow(id,f,stream,dt,floor,locate,water);
            const unsigned pending=f.touchSerial-body.seen;
            if(!pending)continue;
            if(pending>Fighter::TouchCount)body.seen=f.touchSerial-Fighter::TouchCount;
            while(body.seen!=f.touchSerial){
                const auto& hit=f.touch(++body.seen);
                if(hit.serial!=body.seen||hit.zone<Chest||hit.zone>Head||
                   hit.guarded||hit.depth<=0||hit.measured.shield)continue;
                if(hit.action==Slash||hit.action==Thrust||hit.detached)
                    strike(id,f,hit,locate(f,hit.zone,hit.right),floor);
            }
        }
    }
    // Build one swept liquid bead with rounded ends. Sample along its
    // trajectory and keep the normals continuous across each section.
    static void bead(Mesh& mesh,const Arc& a){
        const float t=a.age;
        const float fall=cap(1-t*2.9f);
        const float r=a.width*(.54f+.37f*fall);
        const float stride=fminf(t,a.tail*(.15f+.27f*fall));
        V velocity=a.speed-Up*(9.81f*t);
        V axis=velocity.len()>.001f?velocity.unit():Up;
        const float len=fminf(r*(a.tail>.053f?10.f:5.2f),velocity.len()*stride);
        const float stretch=len/r;
        const float curl=cap(stretch*.24f);
        const float tail=velocity.len()>.001f?len/velocity.len():0;
        const V crossline=sideOf(axis),binormal=cross(axis,crossline);
        const float ratio=.96f-.22f*curl;
        const V center=a.point(t);
        const V old=a.point(t-tail);
        V start=old-axis*(r*.78f),last=center+axis*r;
        constexpr int Sides=6;
        V pos[2][Sides],norm[2][Sides];
        constexpr float st[3]={.065f,.7f,.98f};
        const float sizes[3]={.56f-.36f*curl,.93f-.29f*curl,.79f};
        const float incl[3]={-.91f+.53f*curl,-.23f,.61f};
        V outward[Sides];
        constexpr float k=.866025404f;
        constexpr float cs[Sides]={1,.5f,-.5f,-1,-.5f,.5f},sn[Sides]={0,k,k,0,-k,-k};
        for(int j=0;j<Sides;j++)outward[j]=crossline*cs[j]+binormal*(sn[j]*ratio);
        const unsigned back=shade(a.tint,.68f),front=shade(a.tint,1.23f);
        for(int i=0;i<3;i++){
            const int n=i&1;
            const float u=st[i];
            V c=a.point(t-tail*(1-u))+axis*(r*(u*1.09f-.55f));
            for(int j=0;j<Sides;++j){
                pos[n][j]=c+outward[j]*(r*sizes[i]);
                norm[n][j]=(outward[j]+axis*incl[i]).unit();
            }
            auto ring=[&](int a0,int j){
                mesh.put(pos[a0&1][j],norm[a0&1][j],a0==0?back:a0==1?a.tint:front);
            };
            for(int j=0;j<Sides;++j){
                int h=(j+1)%Sides;
                if(i==0){
                    mesh.put(start,axis*(-1),back);ring(i,h);ring(i,j);
                }else{
                    ring(i-1,j);ring(i-1,h);ring(i,h);
                    ring(i-1,j);ring(i,h);ring(i,j);
                }
                if(i==2){ring(i,j);ring(i,h);mesh.put(last,axis,front);}
            }
        }
    }
    void draw(Mesh& mesh)const{
        for(const auto& m:marks)if(m.width>0){
            const float r=m.width*cap(.32f+m.age*9)*cap((11-4*m.wet-m.age)*1.7f);
            const V along=m.along*(r*1.45f),across=m.along.right()*r;
            V last=m.point+along;
            for(int i=1;i<=9;++i){
                const float a=i*Tau/9;
                const V tip=m.point+(along*cosf(a)+across*sinf(a))*(1+.15f*sinf(4*a));
                mesh.tri(m.point,last,tip,m.age<.71f?0x860818:0x570e11);
                last=tip;
            }
        }
        for(const auto& a:arcs)if(a.width>0&&a.age>=0)bead(mesh,a);
    }
};
} // namespace Sand
