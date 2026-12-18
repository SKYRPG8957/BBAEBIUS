#include "../Source/BBAEBIUS/Performance.h"
#include "../Source/BBAEBIUS/BodyReaction.h"
#include "../Source/BBAEBIUS/StrikePath.h"
#include "../Source/BBAEBIUS/Footing.h"
#define BBAEBIUS_STRIDE_TEST
#include "../Source/BBAEBIUS/CastMotion.cpp"
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <limits>

using namespace Sand;
namespace {
constexpr float upper=30.98f,lower=31.68f; // centimetres
Fighter grounded(bool point,bool npc,bool lost){
    Fighter f;
    f.ankle=f.grounded=true;f.skill=.78f;f.trauma.low=1;f.severed=lost;
    f.face={1,0,0};f.start(point?Thrust:Slash,.5f,npc);
    return f;
}
CrawlArm arm(const Fighter& f,float kick=0){
    auto body=BodyReaction::derive(f,1,0);
    const auto cue=PerformanceCue::actor(f,0,false,0,false,kick);
    return CrawlArm::sample(cue,body.active&&body.low&&body.support.grounded,body.shieldArm);
}
void limits(){
    auto f=grounded(false,false,false);
    f.swing=.38f;
    const auto cue=PerformanceCue::actor(f,0,false,0);
    auto solve=arm(f);
    assert(solve.active&&!CrawlArm::sample(cue,false,true).active);
    V e{},w{};
    assert(!solve.solve({},0,lower,e,w)&&!solve.solve({},upper,0,e,w));
    const float invalid=std::numeric_limits<float>::quiet_NaN();
    assert(!solve.solve({0,0,invalid},upper,lower,e,w));
    auto bad=cue;bad.phase=invalid;
    assert(!CrawlArm::sample(bad,true,true).active);
    auto copy=f;copy.grounded=false;assert(!arm(copy).active);
    copy=f;copy.ankle=false;assert(!arm(copy).active);
    copy=f;copy.move=Bash;assert(!arm(copy).active);
    copy=f;copy.interrupt();assert(!arm(copy).active);
    copy=f;copy.finish(Condition::Immediate);assert(!arm(copy).active);
    copy=f;copy.mounted=true;assert(!arm(copy).active);
    for(V shoulder:{V{43,22,24},V{52,17,6},V{42,27,41},V{39,18,47}}){
        for(auto stroke:{solve,arm(f,1)}){
            assert(stroke.solve(shoulder,upper,lower,e,w));
            assert(e.z>=7&&w.z>=12);
            assert(fabsf((e-shoulder).len()-upper)<.001f&&fabsf((w-e).len()-lower)<.001f);
        }
    }
    // A short arm must bend, never stretch to reach a far goal.
    solve.goal={130,15,20};
    assert(solve.solve({40,24,21},22,24,e,w));
    assert((w-V{40,24,21}).len()<46&&fabsf((w-e).len()-24)<.001f);
}
struct Stats {
    int frames=0,contacts=0;
    float elbow=100,wrist=100,error=0,peak=0;
};
void stroke(int hz,bool point,bool npc,bool lost,Stats& stats){
    auto f=grounded(point,npc,lost);
    const auto control=AttackMotion::pose(f,0);
    const float dt=1.f/hz,start=f.swing;
    V previous{};
    int frames=0;
    auto hand=[&](float swing){
        f.swing=swing;
        const auto solver=arm(f);
        V e,w;
        const float u=swing/start;
        const V shoulder{45+4*sinf(u*Tau),23+2*sinf(u*Tau),24+12*cosf(u*Tau)};
        assert(solver.active&&solver.solve(shoulder,upper,lower,e,w));
        const float err=fmaxf(fabsf((shoulder-e).len()-upper),fabsf((w-e).len()-lower));
        assert(err<.001f&&e.z>=7&&w.z>=12&&e.y>0);
        stats.elbow=fminf(stats.elbow,e.z);stats.wrist=fminf(stats.wrist,w.z);
        stats.error=fmaxf(stats.error,err);
        return w;
    };
    for(float t=start;t>0;t-=dt){
        const V w=hand(t);
        if(frames++)stats.peak=fmaxf(stats.peak,(w-previous).len()/dt);
        previous=w;
    }
    stats.frames+=frames;
    const V target=hand(.38f)*.01f+V{point?1.14f:.81f,0,0};
    auto frame=[&](float swing){
        StrikePath::Frame x;x.hand=hand(swing)*.01f;
        const auto m=AttackMotion::pose(f,0);
        x.rig.blade={x.hand+m.axis*.115f,x.hand+m.axis*1.14f,.033f};
        assert(x.rig.blade.b.z>x.rig.blade.radius);
        x.rig.body[x.rig.count++]={{target,target,.061f},11,Leg,true,true,false};
        return x;
    };
    StrikePath sweep;
    StrikePath::Action action;
    action.active=true;action.thrust=point;action.victim=1;action.power=.61f;
    int hits=0;
    for(float t=start;t>.16f;t-=dt){
        const auto w=control.window(t,t-dt);
        if(!w.valid())continue;
        auto x=frame(t-dt*w.from),y=frame(t-dt*w.to);
        StrikePath::Hit h;
        if(sweep.sample(action,x,y,dt*(w.to-w.from),h)){
            ++hits;
            assert(h.touch.foot&&h.touch.zone==Leg&&h.touch.point.z>0);
            assert(h.kind==(point?StrikePath::Kind::Thrust:StrikePath::Kind::SideCut));
        }
    }
    assert(hits==1);stats.contacts+=hits;
}
}
int main(){
    limits();
    for(int hz:{30,60,120}){
        Stats s;
        for(bool point:{false,true})for(bool npc:{false,true})for(bool lost:{false,true})
            stroke(hz,point,npc,lost,s);
        std::printf("C04b %d Hz %d poses %d hits, min elbow/wrist %.2f/%.2f cm, error %.6f cm, peak %.2f cm/s\n",
            hz,s.frames,s.contacts,s.elbow,s.wrist,s.error,s.peak);
        assert(s.peak<570&&s.contacts==8);
    }
}
