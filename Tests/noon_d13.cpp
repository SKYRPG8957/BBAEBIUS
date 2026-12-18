#include "../Source/BBAEBIUS/ImpactFlow.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

using namespace Sand;

namespace {
using Flow=ImpactFlow;
using Thread=Flow::Filament;
enum Case { Turn, ArmLoss, Swap, Teleport, Landing, Guarded, Miss };
constexpr const char* names[]={"turn","separation","swap","teleport","landing","guard","miss"};

// Measure the emitted tube, not just the distance between its two ends.
// Each strip has seven quads. Their first and last vertices are matching
// samples on the old and new ring, respectively.
struct Tube {
    float length=0,radius=0;
    int strips=0;
};
Tube measure(const Thread& thread,V origin,float age,Mesh& mesh) {
    mesh.size=0;
    thread.draw(mesh,origin,age);
    constexpr int sides=7, stride=6*sides;
    assert(mesh.size%stride==0 && mesh.size<=2*Thread::Max*stride);
    Tube tube;
    V prev=origin;
    for(int i=0;i<mesh.size;i+=stride){
        V a{},b{};
        for(int j=0;j<sides;++j){
            a=a+mesh.data[i+j*6].p;
            b=b+mesh.data[i+j*6+5].p;
        }
        a=a*(1.f/sides);b=b*(1.f/sides);
        assert((a-prev).len()<.00003f);
        tube.length+=(b-a).len();
        tube.radius=fmaxf(tube.radius,fmaxf((a-mesh.data[i].p).len(),(b-mesh.data[i+5].p).len()));
        ++tube.strips;prev=b;
    }
    return tube;
}
float beadReach(const Flow& flow,Mesh& m) {
    float reach=0;
    for(const auto& a:flow.arcs)if(a.width>0 && a.age>=0){
        m.size=0;
        Flow::bead(m,a);
        const auto point=a.point(a.age);
        for(int i=0;i<m.size;++i)reach=fmaxf(reach,(m.data[i].p-point).len());
    }
    return reach;
}
V socket(const Fighter& f,int,bool right) {
    return f.p+Up*(f.severed?1.43f:1.25f)+f.face.right()*(right?.24f:-.24f);
}

// Same speed and radius, three supply levels. A turn through a stationary
// socket must break the old bridge even without a position discontinuity.
void breakup() {
    Mesh mesh;
    const V p{1,2,1.3f},v{2,0,0};
    auto pulse=[&](float pressure){
        Thread t;
        for(int i=0;i<3;++i)t.add(p,v,i*.017f,.011f,0,pressure);
        return measure(t,p,.05f,mesh);
    };
    const Tube high=pulse(1),low=pulse(.56f),off=pulse(.16f);
    // The first two recent samples still fit, but the oldest is free.
    assert(high.length>.095f && low.length>.06f && low.length<.07f);
    assert(low.radius<high.radius && off.strips==0);
    Thread turn;
    turn.add(p,v,0,.011f,0);
    turn.add(p,{0,2,0},.018f,.011f,0);
    const auto fresh=measure(turn,p,.033f,mesh);
    assert(fresh.length>.025f && fresh.length<.035f);
    assert(!measure(turn,p,.095f,mesh).strips);
    // Rounding a scheduled release into this tick must not blank the
    // previous sample while its new bead is already visible.
    Flow flow;
    Fighter f;
    f.face={1,0,0};
    Flow::Source s;
    s.prev=p;s.normal=s.lastFacing=f.face;s.pressure=1;s.life=.4f;s.next=.014f;
    s.thread.add(p,v,0,.011f,0);
    auto fixed=[&](const Fighter&,int,bool){return p;};
    flow.follow(0,f,s,s.next-.0000005f,0,fixed,0);
    assert(flow.emitted==1 && flow.arcs[0].age==0 && measure(s.thread,p,s.age,mesh).strips>0);
    for(int i=0;i<120;++i){
        const float time=i*.006f;
        turn.add(p+dir(time*6)*.1f,dir(time*11)*2,time,.011f,0);
        measure(turn,p+dir(time*6)*.1f,time+.005f,mesh);
        for(int j=0;j<mesh.size;j+=3){
            const Vertex* q=mesh.data+j;
            const V n=cross(q[1].p-q[0].p,q[2].p-q[0].p);
            assert(n.len()>1.e-10f && dot(n,q[0].n+q[1].n+q[2].n)>0);
        }
    }
}

// Each free arc keeps its analytic trajectory and lands exactly once,
// including a delayed release over a wet deck.
void landing(int hz) {
    Game g;
    Flow flow;
    g.climate.water=g.climate.rain=1;
    flow.step(g,0,DeckZ,socket);
    flow.drop(0,{1,2,DeckZ+.41f},{.7f,-.32f,-1},DeckZ,.01f,.05f,.025f);
    const auto original=flow.arcs[0];
    const auto end=original.point(original.land);
    for(int i=1;i<=hz;++i){
        g.roundTime=float(i)/hz;
        flow.step(g,1.f/hz,DeckZ,socket);
        if(g.roundTime<original.land+.025f){
            assert(!flow.landed && flow.arcs[0].width>0);
        }else{
            assert(flow.landed==1 && !flow.arcs[0].width);
            assert((flow.marks[0].point-end-Up*.004f).len()<.00001f);
            assert(flow.marks[0].wet==1);
        }
    }
    assert(flow.landed==1);
}

// Replay the native ImpactCheck.inl attack schedule. Only bone transforms
// are synthetic. Frame numbers refer to the original 60 Hz capture.
void replay() {
    Game g;
    g.field=true;g.climate.random.seed=1926;g.restart();
    g.level=1;g.climate.forced=Climate::Clear;
    g.round();g.yaw=Tau*.25f;g.think=95;g.climate.thunder=90;
    g.a.p={0,-.83f,0};g.b.p={0,.83f,0};
    g.a.face={0,1,0};g.b.face={0,-1,0};g.b.root=95;g.b.skill=.93f;
    Flow flow;
    Mesh mesh;
    bool visible=false;
    int observed=0;
    for(int frame=0;frame<198;++frame){
        if(frame==11||frame==88){g.b.target=Arm;g.b.start(Slash,1.f,true);}
        g.tick(1.f/60,frame>145&&frame<164?Guard:0);
        flow.step(g,1.f/60,0,socket);
        if(!g.a.severed)continue;
        const auto& s=flow.roster[0].streams[0];
        Tube tube=measure(s.thread,s.prev,s.age,mesh);
        const float reach=beadReach(flow,mesh);
        if(frame==133||frame==164){
            ++observed;
            std::printf("Impact0_%03d  length %.2f mm  radius %.2f mm  bead %.2f mm  emitted %u  marks %u\n",
                        frame,1000*tube.length,1000*tube.radius,1000*reach,flow.emitted,flow.landed);
            assert(tube.length<.09f);
        }
        if(frame>=127&&frame<=132&&tube.length>.025f)visible=true;
        assert(tube.length<=.15f && tube.radius<.009f && reach>0 && reach<.04f);
    }
    assert(observed==2 && visible && g.a.severed && flow.events==2 && flow.landed>0);
}

struct Stats {
    float length=0,continuous=0,last=0;
    int live=0,vertices=0;
    unsigned peak=0,total=0,marks=0;
};
Stats scenario(Case which,int hz) {
    const float dt=1.f/hz;
    const bool team=which==Swap, quiet=which==Guarded||which==Miss;
    const float floor=which==Landing?DeckZ:0;
    Game g;
    g.field=true;
    if(team){g.series=Series::Story;g.level=7;}
    g.round();
    assert(g.card.teams()==team);
    if(which==Landing)g.climate.rain=g.climate.water=1;
    auto victim=[&]() -> Fighter& {return !team?g.a:g.b.slot==0?g.b:g.lanes[0].rival;};
    auto& f=victim();
    f.p={0,0,floor};f.face={1,0,0};
    const float full=f.hp;
    if(which==Miss){
        g.b.p={10,0,floor};g.b.face={-1,0,0};g.b.target=Arm;g.b.start(Slash,1,true);
        assert(g.b.swing>0);
        for(int i=0;i<2*hz&&g.b.swing>0;++i)g.strike(g.b,f,dt);
        assert(!g.b.swing&&!f.touchSerial);
    }else{
        f.block=which==Guarded;
        f.receive(Slash,Arm,1,1,true,0);
        if(which==ArmLoss)f.receive(Slash,Arm,1,1,true,0);
        assert(f.severed==(which==ArmLoss));
        if(which==Guarded)assert(f.touch(1).guarded);
    }
    const float hp=f.hp,bleed=f.bleed,warmth=f.warmth;
    const unsigned rng=g.rng.seed,fx=g.effects.seed;
    if(quiet)assert(hp==full&&!bleed);
    else assert(hp<full&&bleed>0);
    const unsigned hits=quiet?0:which==ArmLoss?2:1;
    const int owner=team?1:0;
    Flow flow;
    Mesh mesh;
    Stats s;
    float continuous=0;
    Flow::Arc first;
    bool followed=false;
    const int change=hz/30;
    for(int i=0;i<=5*hz;++i){
        g.roundTime=i*dt;
        if(i==change){
            if(team)g.swapFocus(g.lanes[0]);
            if(which==Turn)victim().face={-1,0,0};
            if(which==Teleport)victim().p.x+=4;
        }
        if(i)victim().p.y+=dt*.47f;
        const auto before=flow.emitted;
        flow.step(g,i?dt:0,floor,socket);
        const auto after=flow.emitted;
        s.peak=std::max(s.peak,after-before);
        assert(flow.events==hits && after-before<=Flow::Capacity);
        flow.step(g,0,floor,socket);
        assert(flow.events==hits && flow.emitted==after);
        const auto& actor=victim();
        assert(actor.hp==hp&&actor.bleed==bleed&&actor.warmth==warmth);
        assert(g.rng.seed==rng && g.effects.seed==fx);
        if(team)assert(&actor==g.bySlot(0)&&flow.roster[1].seen==1&&!flow.roster[2].seen);
        if(!quiet){
            if(!i)first=flow.arcs[0];
            if(i>0 && g.roundTime<first.land-.0001f){
                const auto& a=flow.arcs[0];
                assert(a.width>0 && a.owner==owner && (a.origin-first.origin).len()==0);
                assert((a.speed-first.speed).len()==0);
                assert((a.point(a.age)-first.point(g.roundTime)).len()<.00003f);
            }
            for(unsigned j=before;j<after;++j){
                const auto& a=flow.arcs[j%Flow::Capacity];
                assert(a.owner==owner);
                if(i>=change){
                    assert((a.origin-socket(actor,Arm,false)).len()<.075f);
                    followed=true;
                }
            }
        }
        int live=0;
        for(const auto& a:flow.arcs)if(a.width>0)++live;
        s.live=std::max(s.live,live);
        float length=0;
        for(const auto& stream:flow.roster[owner].streams)if(stream.life>0){
            const auto tube=measure(stream.thread,stream.prev,stream.age,mesh);
            length=fmaxf(length,tube.length);
            assert(tube.length<=.15f);
        }
        continuous=length>0?continuous+dt:0;
        if(length>0)s.last=g.roundTime;
        s.continuous=fmaxf(s.continuous,continuous);
        s.length=fmaxf(s.length,length);
        mesh.size=0;
        flow.draw(mesh);
        s.vertices=std::max(s.vertices,mesh.size);
        assert(mesh.size%3==0 && mesh.size<23500);
        if(quiet)assert(mesh.size==0 && !flow.landed && !after);
    }
    s.total=flow.emitted;s.marks=flow.landed;
    for(const auto& a:flow.arcs)assert(!a.width);
    for(const auto& m:flow.marks)if(m.width>0)assert(fabsf(m.point.z-floor-.004f)<.00001f);
    assert(s.live<=Flow::Capacity && s.marks<=s.total);
    if(!quiet)assert(followed && s.marks>0 && s.continuous<.24f);
    if(which==ArmLoss)assert(s.length>.03f && s.last<2.6f);
    for(int i=0;i<60;++i){g.roundTime+=.25f;flow.step(g,.25f,floor,socket);}
    mesh.size=0;flow.draw(mesh);
    assert(!mesh.size&&flow.landed==s.marks&&flow.emitted==s.total);
    g.round();flow.step(g,dt,0,socket);
    assert(!flow.emitted&&!flow.events&&!flow.landed);
    std::printf("%3d %-10s %6.1f %6.1f %7.1f %3u %3u %3u %3d %5d\n",hz,names[which],
                s.length*1000,s.continuous*1000,s.last*1000,s.marks,s.total,s.peak,s.live,s.vertices);
    return s;
}

// A late frame plus a full contact ring on every fighter must not create
// a backlog. Replaying the same frame is read-only, including at capacity.
void crowd() {
    Game g;
    g.field=true;g.series=Series::Story;g.level=7;g.round();
    auto load=[](Fighter& f) {
        f.hp=f.maxHp=1000;
        for(int zone:{Arm,Chest,Leg,Head})f.receive(Slash,zone,1,1,false,0);
    };
    load(g.a);load(g.b);
    for(auto& lane:g.lanes){load(lane.ally);load(lane.rival);}
    Flow flow;
    Mesh m;
    int peakVerts=0;
    unsigned peak=0;
    for(int i=0;i<5;++i){
        const unsigned before=flow.emitted;
        g.roundTime=i*.25f;
        flow.step(g,2,0,socket);
        assert(flow.events==Flow::Actors*Fighter::TouchCount);
        assert(flow.emitted-before<=Flow::Capacity);
        for(const auto& body:flow.roster)assert(body.seen==Fighter::TouchCount);
        if(!i){
            bool present[Flow::Actors]={};
            for(const auto& a:flow.arcs)if(a.width>0){
                assert(a.owner>=0 && a.owner<Flow::Actors);
                present[a.owner]=true;
            }
            for(bool seen:present)assert(seen);
        }
        peak=std::max(peak,flow.emitted-before);
        const unsigned issued=flow.emitted;
        flow.step(g,0,0,socket);
        assert(flow.emitted==issued);
        m.size=0;flow.draw(m);
        peakVerts=std::max(peakVerts,m.size);
        assert(m.size<=Flow::MaxMarks*27+Flow::Capacity*108+Flow::Actors*Flow::Streams*Thread::Max*84);
    }
    assert(flow.landed>0 && flow.landed<=flow.emitted);
    std::printf("10 actors x 4 contacts: peak %u arcs/step, %d vertices, %zu bytes per flow\n",
                peak,peakVerts,sizeof(Flow));
}
} // namespace

int main() {
    breakup();
    for(int hz:{30,60,120})landing(hz);
    replay();
    std::puts("Hz  case        max-mm run-ms last-ms marks all peak live verts");
    for(Case c:{Turn,ArmLoss,Swap,Teleport,Landing,Guarded,Miss}){
        const Stats a=scenario(c,30);
        for(int hz:{60,120}){
            const Stats b=scenario(c,hz);
            assert(b.total==a.total&&b.marks==a.marks);
        }
    }
    crowd();
}
