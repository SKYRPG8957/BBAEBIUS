#pragma once
#include "SandRelief.h"
#include "Scene.h"
#include <cmath>

namespace Sand {

// A view of resolved contacts. The original ContactDrops owns slow drips.
// No gameplay RNG, callbacks into combat, per-frame emit loops or camera lock.
struct ImpactFlow {
    static constexpr int Actors=10, Capacity=224, MaxMarks=96, Streams=4;
    static constexpr float MarkOffset=.004f; // Stored landing height above the collision plane.
    struct Arc {
        V origin{},speed{};
        float age=0,floor=0,land=0,width=0,tail=0;
        unsigned tint=0;
        int owner=0;
        V point(float t)const{return origin+speed*t-Up*(4.905f*t*t);}
    };
    struct Spot {
        V point{},along{};
        float age=0,width=0,wet=0,skim=0;
        unsigned grain=0;
        V bed{}; // Local sand gradients dz/dx, dz/dy and centre displacement in m.
    };
    // Store short, independent emission samples. A live bridge forms only
    // between adjacent high-pressure samples in the same pulse. Past drops
    // retain their original trajectory when the hand or victim moves.
    struct Knot {
        V origin{},velocity{};
        float born=-10,width=0;
    };
    struct Filament {
        static constexpr int Max=8;
        Knot knots[Max]{};
        unsigned write=0;
        float floor=0,strength=0;
        static constexpr float Threshold=.24f;
        void add(V origin,V v,float time,float width,float base,float pressure=1.f){
            if(!(pressure>Threshold && width>=.005f) || !std::isfinite(time) || !std::isfinite(base) ||
               !finitePoint(origin) || !finitePoint(v)){
                write=0;
                return;
            }
            if(write){
                const auto& last=knots[(write-1)%Max];
                // A new pulse or a redirected jet cannot regrow the old bridge.
                if(time<=last.born || time-last.born>.043f || (origin-last.origin).len()>.18f ||
                   dot(last.velocity,v)<.82f*last.velocity.len()*v.len())write=0;
            }
            floor=base;
            strength=cap((pressure-Threshold)/(1-Threshold));
            knots[write++%Max]={origin,v,time,width};
        }
        struct Node {
            V point,along;
            float radius,age;
        };
        // Walk from the current socket towards older ballistic samples. When
        // the neck breaks, their Arc positions and landing times are untouched.
        int path(Node (&nodes)[Max+1],V anchor,float time)const{
            if(!write || !std::isfinite(time) || !finitePoint(anchor) || anchor.z<floor+.013f)return 0;
            const Knot& head=knots[(write-1)%Max];
            const float reach=.019f+.126f*strength;
            const float lifetime=.021f+.053f*strength;
            const float fade=cap((lifetime-(time-head.born))/.012f);
            const float base=fminf(.0075f,head.width*(.29f+.25f*strength))*(.32f+.68f*fade);
            nodes[0]={anchor,{},base,0};
            float length=0;
            V last{},first{};
            int count=0;
            for(unsigned i=0;i<write&&i<Max;++i){
                const Knot& sample=knots[(write-1-i)%Max];
                const float age=time-sample.born;
                if(age<0 || age>lifetime)break;
                const V p=sample.origin+sample.velocity*age-Up*(4.905f*age*age);
                if(p.z<floor+sample.width || !finitePoint(p))break;
                const V delta=p-nodes[count].point;
                const float gap=delta.len();
                if(gap<.003f)continue;
                length+=gap;
                if(length>reach)break;
                const V along=delta*(1.f/gap);
                if(!count)first=along;
                else if(dot(last,along)<.84f || dot(first,along)<.72f)break;
                nodes[count].along=count?(last+along).unit():along;
                const float strain=fmaxf(age/lifetime,length/reach);
                const float radius=base*(1-.8f*strain*strain);
                nodes[++count]={p,along,radius,age};
                last=along;
            }
            if(count)nodes[count].radius*=.34f;
            return count;
        }
        void draw(Mesh& m,V anchor,float time)const{
            Node nodes[Max+1];
            const int count=path(nodes,anchor,time);
            if(!count)return;
            constexpr int Sides=7;
            constexpr float co[Sides]={1,.62349f,-.22252f,-.90097f,-.90097f,-.22252f,.62349f};
            constexpr float sn[Sides]={0,.781831f,.974928f,.433884f,-.433884f,-.974928f,-.781831f};
            V left{},lastPos[Sides]{},lastN[Sides]{};
            int rings=0;
            auto ring=[&](V p,V along,float width,float age){
                const V axis=along.unit();
                if(!rings)left=sideOf(axis);
                else left=left-axis*dot(left,axis);
                if(left.len()<.03f)left=sideOf(axis);
                left=left.unit();
                const V upper=cross(axis,left);
                V pos[Sides],ns[Sides];
                for(int i=0;i<Sides;++i){
                    ns[i]=left*co[i]+upper*sn[i];
                    pos[i]=p+ns[i]*width;
                }
                if(rings){
                    const float light=1-.29f*cap(age/.14f);
                    auto put=[&](int i,bool last){
                        const unsigned color=i==1?0xf73737:i==2?0xd91526:i==4?0x800418:0xb40b1a;
                        m.put(last?lastPos[i]:pos[i],last?lastN[i]:ns[i],shade(color,light));
                    };
                    for(int i=0;i<Sides;++i){
                        const int j=(i+1)%Sides;
                        put(i,true);put(j,true);put(j,false);
                        put(i,true);put(j,false);put(i,false);
                    }
                }
                for(int i=0;i<Sides;++i){lastPos[i]=pos[i];lastN[i]=ns[i];}
                ++rings;
            };
            ring(anchor,nodes[0].along,nodes[0].radius,0);
            for(int i=1;i<=count;++i){
                const Node& a=nodes[i-1];
                const Node& b=nodes[i];
                const V delta=b.point-a.point;
                const float gap=delta.len();
                if(gap>2*a.radius){
                    // Halfway along a cubic with shared tangents. Its neck
                    // thins under stretch instead of making a hard elbow.
                    const V middle=mix(a.point,b.point,.5f)+(a.along-b.along)*(.125f*gap);
                    const V axis=delta*1.5f-(a.along+b.along)*(.25f*gap);
                    const float pinch=cap((gap-2*a.radius)/.06f);
                    ring(middle,axis,(a.radius+b.radius)*(.5f-.2f*pinch),.5f*(a.age+b.age));
                }
                ring(b.point,b.along,b.radius,b.age);
            }
        }
    };
    struct Source {
        int zone=Chest;
        bool right=false,detached=false;
        V prev{},normal{},tangent{},offset{},lastFacing{};
        float age=0,life=0,pressure=0,next=0;
        unsigned index=0;
        Filament thread;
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
    bool drop(int id,V start,V velocity,float floor,float width,float tail,float delay=0){
        if(!finitePoint(start)||!finitePoint(velocity)||!std::isfinite(floor)||!(width>0))return false;
        start.z=fmaxf(floor+.008f,start.z);
        const float h=start.z-floor;
        const float land=(velocity.z+sqrtf(sq(velocity.z)+19.62f*h))/9.81f;
        const auto hue=local.roll()<.24f?0xe11c24:local.roll()<.57f?0xb40b1e:0x860718;
        arcs[(emitted++)%Capacity]={start,velocity,-delay,floor,land,width,tail,unsigned(hue),id};
        return true;
    }
    // Static part of M_Harena's world-position offset in Scripts/BuildHarena.py.
    // The material uses world cm. ImpactFlow receives no live footprint map.
    static float sandHeight(float x,float y,float wet){
        auto frac=[](float t){return t-floorf(t);};
        auto hash=[&](float u,float v){
            const float a=frac(u*.1031f),b=frac(v*.1030f),c=frac(u*.0973f);
            const float d=a*(b+33.33f)+b*(c+33.33f)+c*(a+33.33f);
            return frac(((a+d)+(b+d))*(c+d));
        };
        auto noise=[&](float u,float v){
            const float i=floorf(u),j=floorf(v);
            u-=i;v-=j;u=u*u*(3-2*u);v=v*v*(3-2*v);
            const float a=hash(i,j),b=hash(i,j+1);
            return (a+(hash(i+1,j)-a)*u)*(1-v)+(b+(hash(i+1,j+1)-b)*u)*v;
        };
        x*=100;y*=100;
        const float u=.635f*x+.7725f*y,v=.635f*y-.7725f*x;
        const float h=.49f*noise(.0141f*x,.0141f*y)+.28f*noise(.043f*u,.043f*v)
                     +.23f*noise(.132f*x,.132f*y)-.47f;
        const float ripple=sinf(.31f*u+1.41f*sinf(.032f*v)+5*noise(.012f*x,.012f*y));
        return .01f*(Harena::bed(x,y)+h*(1.42f-.46f*wet)+.104f*ripple*(1-wet));
    }
    static V sandBed(V p,float wet,float radius){
        // Sample once on landing. A finite difference over the pool keeps
        // individual grains from tilting the entire mark as it dries.
        const float d=cap(1.3f*radius,.025f,.07f);
        auto height=[&](float x,float y){return sandHeight(p.x+x,p.y+y,wet);};
        const float l=height(-d,0),r=height(d,0),b=height(0,-d),t=height(0,d);
        return {(r-l)/(2*d),(t-b)/(2*d),.25f*height(0,0)+.1875f*(l+r+b+t)};
    }
    void advance(Arc& a,float dt,float water){
        if(a.width<=0)return;
        a.age+=dt;
        if(a.age<a.land)return;
        if(a.width>=.0048f){
            V end=a.point(a.land);
            end.z=a.floor+MarkOffset;
            V smear={a.speed.x,a.speed.y,0};
            const float run=smear.len();
            const float skim=run/fmaxf(.01f,sqrtf(sq(run)+sq(a.speed.z-9.81f*a.land)));
            if(run<.01f)smear={1,0,0};
            // World-space grain uses the existing drop colour. No extra RNG draws.
            auto cell=[](float v){return unsigned(int(cap(v,-10000,10000)*1000));};
            unsigned grain=cell(end.x)*0x9e3779b1u ^ cell(end.y)*0x85ebca77u ^ a.tint;
            grain=(grain^(grain>>16))*0x7feb352du;
            grain^=grain>>15;
            const float radius=a.width*(2.06f+.36f*cap(a.speed.len(),0,5))*(1+.36f*water);
            marks[landed++%MaxMarks]={end,smear.unit(),a.age-a.land,radius,water,skim,grain,
                a.floor==0?sandBed(end,water,radius):V{}};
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
    void strike(int id,const Fighter& f,const Fighter::Touch& hit,V pivot,float floor,unsigned budget=Capacity){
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
        const unsigned count=hit.detached?34u:4u+unsigned((thrust?11:20)*load);
        ++events;
        V tip{};
        for(unsigned i=0;i<count && i<budget;++i){
            // A few coherent strands, then faster, thinner satellites.
            const bool jet=i<(hit.detached?6u:thrust?1u:3u);
            const float fan=(local.roll()-.5f)*(jet?.51f:1.48f);
            const V outward=normal*(.69f+.43f*local.roll());
            V path=outward+tangent*((thrust?.11f:.66f)+fan)+spread*((local.roll()-.5f)*.69f);
            const float scale=jet?.88f+.25f*local.roll():.46f+.92f*local.roll();
            const V v=carry(f)+path.unit()*(pace*scale)+Up*(.14f+local.roll()*(jet?.87f:1.52f));
            const float w=(jet?.0082f+.0077f*load:.0036f+.0061f*local.roll())*(.68f+.32f*load);
            if(i==0)tip=v;
            drop(id,start,v,floor,w,jet?.036f+.027f*local.roll():.005f+.014f*local.roll(),
                 i==0?0:local.roll()*(jet?.032f:.078f));
        }
        if(!hit.detached&&(thrust||load<.39f))return;
        auto& s=source(roster[id],hit.zone,hit.right);
        const Source empty{};
        s=empty;
        s.thread.add(start,tip,0,.012f*load,floor,load);
        s.zone=hit.zone;s.right=hit.right;s.detached=hit.detached;
        s.prev=start;s.lastFacing=face;s.pressure=load;s.normal=toBody(face,normal);
        s.tangent=toBody(face,tangent);
        // Large forearm sweeps cannot be followed by a static world offset.
        // Reattach the stream to the current socket as the blade goes past.
        s.offset=toBody(face,(start-pivot).len()<.16f?start-pivot:outer*rim);
        s.life=hit.detached?(hit.finalBlow?1.32f:3.08f):.16f+.26f*load;
        s.next=.014f;
    }
    template<class Anchor>
    void follow(int id,const Fighter& f,Source& s,float dt,float floor,Anchor& locate,float water,unsigned budget=Capacity){
        if(s.life<=0||dt<=0)return;
        V pivot=locate(f,s.zone,s.right);
        if(!finitePoint(pivot)){const Source empty{};s=empty;return;}
        const V face=facing(f);
        const V now=pivot+fromBody(face,s.offset);
        const V normal=fromBody(face,s.normal);
        const V tangent=fromBody(face,s.tangent);
        // Never interpolate a fresh release across a socket jump or sudden turn.
        if((now-s.prev).len()>.18f || dot(s.lastFacing,face)<.8f){s.prev=now;s.thread.write=0;}
        s.lastFacing=face;
        if(f.hp<=0)s.life=fminf(s.life,s.age+(s.detached?.96f:.52f));
        const float end=s.age+dt;
        // dt <= .25 s and spacing >= .0175 s. Even a stalled frame has at most 15 releases.
        while(s.next<s.life&&s.next<=end+.000001f){
            if(!budget){s.thread.write=0;s.next=end+.0175f;break;}
            --budget;
            float t=s.next;
            V at=mix(s.prev,now,cap((t-s.age)/dt));
            float fade=cap(1-t/s.life);
            float pulse=cap(1-fmodf(t,.54f)/.183f);
            pulse=pulse*pulse;
            float level=fade*(s.detached?.25f+.75f*pulse:.58f*s.pressure);
            V out=normal+tangent*(.137f*sinf(13*t)+.12f*local.roll())+
                  (s.detached?outside(f,s.zone,s.right)*.54f:V{});
            V v=out.unit()*(.32f+3.12f*level)+carry(f)+Up*(-.45f+.94f*level);
            float width=(.0052f+.0088f*level)*(.82f+.37f*local.roll());
            if(drop(id,at,v,floor,width,.023f+level*.019f)){
                // The scheduling tolerance can put t just past end. Match
                // the bead's zero age instead of hiding a future sample.
                s.thread.add(at,v,fminf(t,end),width*(s.detached?1.02f:1.f),floor,level);
                advance(arcs[(emitted-1)%Capacity],fmaxf(0,end-t),water);
            }
            s.next+=.0175f+.048f*(1-level)*(1-level);
            ++s.index;
        }
        s.prev=now;s.age=end;
        if(end>=s.life){const Source empty{};s=empty;}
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
        // Never overwrite a drop born earlier in this step. Reserve one slot
        // per unread contact before spending the remaining pool on follow-up.
        static_assert(Actors*Fighter::TouchCount<=Capacity);
        const unsigned first=emitted;
        const Fighter* actors[Actors];
        unsigned queued=0;
        for(int id=0;id<Actors;++id){
            actors[id]=id==0?&g.a:g.bySlot(id-1);
            if(!actors[id])continue;
            const unsigned n=actors[id]->touchSerial-roster[id].seen;
            queued+=n>Fighter::TouchCount?Fighter::TouchCount:n;
        }
        for(int id=0;id<Actors;++id){
            const Fighter* p=actors[id];
            auto& body=roster[id];
            if(!p){
                if(body.seen){const Body empty{};body=empty;}
                continue;
            }
            const Fighter& f=*p;
            for(auto& stream:body.streams)
                follow(id,f,stream,dt,floor,locate,water,Capacity-(emitted-first)-queued);
            const unsigned pending=f.touchSerial-body.seen;
            if(!pending)continue;
            if(pending>Fighter::TouchCount)body.seen=f.touchSerial-Fighter::TouchCount;
            while(body.seen!=f.touchSerial){
                const unsigned share=(Capacity-(emitted-first))/queued;
                --queued;
                const auto& hit=f.touch(++body.seen);
                if(hit.serial!=body.seen||hit.zone<Chest||hit.zone>Head||
                   hit.guarded||hit.depth<=0||hit.measured.shield)continue;
                if(hit.action==Slash||hit.action==Thrust||hit.detached)
                    strike(id,f,hit,locate(f,hit.zone,hit.right),floor,share);
            }
        }
    }
    // Build one swept liquid bead with rounded ends. Sample along its
    // trajectory and keep the normals continuous across each section.
    static void bead(Mesh& mesh,const Arc& a){
        const float t=a.age;
        // A released bead rounds off quickly. Its trajectory, landing width
        // and stain are independent of this short-lived visual stretch.
        const float early=cap(1-t/.085f);
        const float r=fmaxf(.00185f,a.width*(.42f+.18f*early));
        const V velocity=a.speed-Up*(9.81f*t);
        const float speed=velocity.len();
        const V axis=speed>.001f?velocity.unit():Up;
        const float stride=fminf(t,a.tail*(.07f+.20f*early));
        const float len=fminf(r*(.39f+2.25f*early),speed*stride);
        const float curl=cap(len/r*.24f);
        const float tail=speed>.001f?fminf(len/speed,speed*.09f):0;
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
    static bool fitPlank(Vertex (&rim)[11],V p){
        // Match FRaisedBridge in ArenaStage.inl, including the 6.8 mm seams.
        // Fit only the part of the footprint supported by the landing plank.
        constexpr float X=DeckX+.38f,Y=DeckY+.38f,pitch=2*X/52;
        if(fabsf(p.x)>=X || fabsf(p.y)>=Y)return false;
        const float start=floorf(p.x/pitch)*pitch;
        V lo=rim[0].p,hi=lo;
        for(const auto& v:rim){
            lo.x=fminf(lo.x,v.p.x);hi.x=fmaxf(hi.x,v.p.x);
            lo.y=fminf(lo.y,v.p.y);hi.y=fmaxf(hi.y,v.p.y);
        }
        const float left=fmaxf(lo.x,start+.0034f),right=fminf(hi.x,start+pitch-.0034f);
        const float bottom=fmaxf(lo.y,-Y),top=fminf(hi.y,Y);
        if(right-left<.0001f || top-bottom<.0001f)return false;
        if(left==lo.x && right==hi.x && bottom==lo.y && top==hi.y)return true;
        const float sx=(right-left)/(hi.x-lo.x),sy=(top-bottom)/(hi.y-lo.y);
        for(auto& v:rim){
            v.p.x=left+(v.p.x-lo.x)*sx;
            v.p.y=bottom+(v.p.y-lo.y)*sy;
        }
        return true;
    }
    static void stain(Mesh& mesh,const Spot& m){
        const float fade=cap((11-4*m.wet-m.age)*1.7f);
        const float r=m.width*cap(.32f+m.age*9)*fade;
        // During the last fraction of the fade, rim points can round onto
        // one another at the far side of the arena (float world coordinates).
        if(r<.0002f)return;
        const bool deck=m.point.z==DeckZ+MarkOffset;
        auto sample=[&](int shift){return float((m.grain>>shift)&255u)/255.f;};
        const float lean=2*sample(0)-1,spread=sample(8),pool=sample(16);
        const float slip=m.skim*(.86f+.14f*m.wet);
        const float length=1.10f+.36f*slip+.10f*spread;
        const float breadth=1.13f-.16f*slip+.08f*(pool-.5f);
        const float reach=slip*(.24f+.33f*spread+(deck?.09f:0.f));
        // Keep the recorded ballistic landing intact. Only the visible
        // footprint follows the local tangent of the displaced surface.
        V center=m.point-Up*MarkOffset;
        center.z+=m.bed.z+(deck?.00022f:.00079f)+.00018f*sample(24);
        const V along=(m.skim<.08f?dir(Tau*spread):m.along)*r,across=along.right();
        const float fresh=cap(1-m.age/(1.05f+.72f*m.wet+(deck?.3f:0.f)));
        const Tint dye=(unsigned(87+47*fresh)<<16)|(unsigned(14-6*fresh)<<8)|unsigned(17+7*fresh);
        const float tone=(.9f+.17f*pool)*(.76f+.24f*fade);

        // Five pairs of rim samples and one leading tip. Triangulating across
        // the pool buys two more outline samples within the old nine triangles.
        constexpr float x[]={.84125f,.41542f,-.14231f,-.65486f,-.95949f};
        constexpr float y[]={.54064f,.90963f,.98982f,.75575f,.28173f};
        Vertex rim[11];
        rim[0]={center+along*(length+reach)+across*(.13f*lean),Up,shade(dye,tone*.86f)};
        const int fork=int((m.grain>>24)%3)+1;
        for(int i=0;i<5;++i){
            const float u=x[i],front=fmaxf(0,u);
            const float width=y[i]*breadth*(1-.14f*slip*u);
            const V mid=center+along*(length*u+reach*front*front)+across*(.10f*lean*u);
            for(int side=0;side<2;++side){
                const float sign=side?-1.f:1.f;
                const float lip=(i==fork && sign*lean>0)?(.07f+.09f*spread)*(1-.4f*m.wet):0;
                const V p=mid+across*(sign*(width+lip)+lean*.055f*y[i]);
                rim[1+2*i+side]={p,Up,shade(dye,tone*(1-.11f*u-.6f*lip+.035f*sign*lean))};
            }
        }
        if(deck && !fitPlank(rim,center))return;
        if(!deck){
            const V normal=V{-m.bed.x,-m.bed.y,1}.unit();
            for(auto& v:rim){
                v.p.z+=m.bed.x*(v.p.x-center.x)+m.bed.y*(v.p.y-center.y);
                v.n=normal;
            }
        }
        auto put=[&](int i){mesh.put(rim[i].p,rim[i].n,rim[i].color);};
        put(0);put(1);put(2);
        for(int i=1;i<9;i+=2){
            put(i);put(i+2);put(i+1);
            put(i+1);put(i+2);put(i+3);
        }
    }
    void draw(Mesh& mesh,float archivedAbove=10.f)const{
        for(const auto& m:marks)if(m.width>0&&m.width<archivedAbove)stain(mesh,m);
        for(const auto& body:roster)if(body.seen)
            for(const auto& s:body.streams)if(s.life>0)s.thread.draw(mesh,s.prev,s.age);
        for(const auto& a:arcs)if(a.width>0&&a.age>=0)bead(mesh,a);
    }
};
} // namespace Sand
