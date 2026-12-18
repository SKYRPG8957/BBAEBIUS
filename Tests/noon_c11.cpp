#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#define BBAEBIUS_EDGE_TEST
#include "../Source/BBAEBIUS/EdgeRig.inl"
#include "../Source/BBAEBIUS/CombatBreath.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
namespace {
using Cue=PerformanceCue;
using Motion=AttackMotion;
using Line=Motion::Line;
using Sample=MeasuredStrike::Pose;
constexpr float tolerance=.00001f;
static_assert(Motion::ContactAt-.122f-.1251f>Motion::ReturnSpan);

void timing(){
    int tests=0;
    float sum=0,largest=0;
    for(int move:{Slash,Thrust,Swing,Smash,Trip,Bash})for(int style:{0,1})
    for(bool npc:{false,true})for(auto kit:{School::Open,School::Murmillo,School::Hoplomachus,School::Retiarius}){
        if(move==Bash&&!usesShield(kit))continue;
        Fighter f;f.school=kit;f.start(move,.35f,npc);
        // Isolate the visual response to exertion from the game's different
        // wind-up times. No writes to stamina, cooldown or impact timing.
        Fighter g=f;g.breath=0;g.trauma.fatigue=1;
        for(float at:{f.swing,.38f,.258f,.133f,Motion::ReturnSpan,.077f,.034f,.0001f}){
            f.swing=g.swing=at;
            auto a=Motion::pose(f,style),b=Motion::pose(g,style);
            assert(a.clip>=0&&a.clip==b.clip&&a.line==b.line);
            assert(a.lead==b.lead&&a.follow==b.follow&&(a.axis-b.axis).len()==0);
            assert(f.cool==g.cool&&f.wind==g.wind&&g.breath==0&&f.swing==at);
            if(at>=Motion::ReturnSpan)assert(a.phase==b.phase&&a.take==b.take);
            if(at==.077f){
                const float lag=a.phase-b.phase;
                assert(lag>.005f&&lag<.045f&&a.take>b.take&&a.take-b.take<.06f);
                sum+=lag;largest=fmaxf(largest,lag);++tests;
            }
            if(at==.0001f)assert(a.phase>.9999f&&b.take>.9999f);
        }
    }
    assert(tests==92);
    std::printf("C11 %d paired recoveries lag %.5f max %.5f at 77 ms left\n",tests,sum/tests,largest);
}
struct Batch {
    int swings=0,poses=0,released=0,stale=0;
    float last=0,peakRate=0;
};
void sweep(int hz,Batch& stats){
    const float dt=1.f/hz;
    for(auto kit:{School::Open,School::Murmillo,School::Thraex,School::Hoplomachus,School::Retiarius,School::Secutor})
    for(int move:{Slash,Thrust,Swing,Smash,Trip,Bash})for(int style:{0,1})
    for(bool npc:{false,true})for(bool wound:{false,true})for(bool tired:{false,true})for(float power:{.35f,.82f}){
        if(move==Bash&&!usesShield(kit))continue;
        Fighter f;f.hp=500;f.school=kit;f.face=dir(.45f);
        if(tired){f.breath=5;f.trauma.fatigue=.9f;}
        if(wound){f.rightArmInjury=.86f;f.trauma.grip=.71f;}
        f.start(move,power,npc);
        const float wind=f.wind,cool=f.cool;
        float alpha=0,phase=0,take=0,prior=f.swing,lastWeight=1,previous=1;
        for(;f.swing>0;f.swing=fmaxf(0,f.swing-dt)){
            const auto cue=Cue::actor(f,style,false,0);
            const auto m=BladeMount::motion(f,style,cue);
            assert(cue.clip==m.clip&&cue.attack==m.line&&cue.clip>=10&&cue.clip<=15);
            assert(m.phase==cue.phase&&m.phase+tolerance>=phase&&m.phase<=1);
            assert(m.take+tolerance>=take&&m.take<=1);
            assert(cue.weight>=0&&cue.weight<=1&&cue.poseScale>=1&&cue.poseScale<=5);
            const auto span=m.window(prior,f.swing);
            if(span.valid())assert(cue.poseScale==1&&f.swing>Motion::ReturnSpan);
            if(f.swing>=Motion::ReturnSpan)assert(cue.weight==m.weight&&cue.poseScale==1);
            const float change=cue.weight-alpha;
            alpha+=cap(change,-11*dt,11*dt);
            if(f.swing<=Motion::ReturnSpan){
                assert(!span.valid()&&fabsf(alpha-cue.weight)<tolerance);
                assert(m.weight<=lastWeight+tolerance&&cue.weight<=previous+tolerance);
                assert(fabsf(cue.influence(2,alpha)-m.weight)<tolerance);
                // An old gait weight cannot brighten the fading strike.
                assert(cue.influence(2,1)<=m.weight+tolerance);
                stats.peakRate=fmaxf(stats.peakRate,fabsf(change)/dt);
                lastWeight=m.weight;previous=cue.weight;
                ++stats.released;
            }
            for(int j=1;j<=18;++j){
                const float w=cue.influence(j,alpha);
                assert(w>=0&&w<=1&&cue.influence(j,0)==0);
            }
            phase=m.phase;take=m.take;prior=f.swing;++stats.poses;
        }
        assert(f.wind==wind&&f.cool==cool&&f.hp==500);
        // FMeasuredPose::Update switches via the previous clip above .02.
        stats.last=fmaxf(stats.last,alpha);stats.stale+=alpha>.02f;
        f.speed=4.7f;
        auto run=Cue::actor(f,style,true,.12f);
        assert(run.move()&&run.poseScale==1&&run.attack==Line::None);
        assert(Cue::actor(f,style,false,0).clip==-1);
        ++stats.swings;
    }
    assert(stats.swings==1120&&stats.released&&stats.stale==0&&stats.peakRate<11.f);
}

void collisions(int hz){
    const float dt=1.f/hz;
    int passed[4]={};
    for(int move:{Slash,Thrust,Swing,Smash,Trip})
    for(int mode=0;mode<4;++mode)for(int style:{0,1})for(bool tired:{false,true}){
        Fighter f,other;f.school=School::Murmillo;f.face=dir(0);
        if(tired){f.breath=3;f.trauma.fatigue=1;}
        f.start(move,.4f,style!=0);
        MeasuredStrike trace;
        StrikePath::Action a;a.bout=7;a.owner=style;a.victim=1-style;
        a.active=true;a.swing=21;a.power=f.force;
        a.guarding=mode>=2;a.parry=mode==3;a.thrust=move==Thrust;a.slide=move==Trip;
        int count=0;unsigned tick=0;
        const float sign=style?1.f:-1.f;
        for(;f.swing>0;f.swing=fmaxf(0,f.swing-dt)){
            assert(MeasuredStrike::swinging(f,other));
            Sample p;p.remaining=f.swing;
            p.motion=Motion::pose(f,style,a.slide);
            // Move a controlled blade across a capsule. The inter-frame
            // hit time comes from the trace, not from the attack anchor.
            const float x=(Motion::ContactAt-f.swing)*5;
            const float height=a.slide?.17f:1.16f;
            const V step=a.thrust?V{x,0,height}:V{0,x*sign,height};
            p.frame.hand=step;
            auto& r=p.frame.rig;
            r.blade={step+V{.14f,0},step+V{1.2f,0},.032f};
            V target{a.thrust?1.2f:.81f,0,height+(mode==0?2.f:0.f)};
            r.body[r.count++]={{target,target,.055f},a.slide?11:8,a.slide?Leg:Arm,true,a.slide,false};
            if(a.guarding)r.body[r.count++]={{target,target,.08f},-2,Arm,false,false,true};
            StrikePath::Hit hit;
            if(trace.sample(a,++tick,p,dt,hit)){
                assert(hit.touch.valid()&&hit.touch.shield==a.guarding);
                assert(hit.seconds>=0&&hit.seconds<=dt&&f.swing>Motion::ReturnSpan);
                if(mode==3)assert(hit.kind==StrikePath::Kind::Parry);
                if(mode==2)assert(hit.kind==StrikePath::Kind::Guard);
                if(mode==1)assert(hit.touch.foot==a.slide);
                ++count;
            }
            assert(!trace.sample(a,tick,p,dt,hit));
        }
        assert(count==(mode!=0));
        ++passed[mode];
    }
    for(int n:passed)assert(n==20);
    std::printf("C11 %d Hz trace miss/body/guard/parry %d/%d/%d/%d\n",hz,passed[0],passed[1],passed[2],passed[3]);
}
void ownership(){
    Fighter f;f.start(Slash,.45f,false);f.swing=.066f;
    auto a=Cue::actor(f,0,false,0);
    assert(a.poseScale>1&&a.weight>0);
    f.severed=true;
    for(int j=12;j<=15;++j)assert(Cue::actor(f,0,false,0).influence(j,1)==0);
    f.ankle=f.grounded=true;f.skill=.86f;f.trauma.low=1;
    auto low=Cue::actor(f,0,false,0);
    assert(low.crawlStrike&&low.poseScale==1&&low.attack==Line::Low);
    for(int j=1;j<=18;++j)assert((low.influence(j,1)>0)==(j>=5&&j<=8));
    f.severed=f.ankle=f.grounded=false;f.trauma.low=0;
    for(int i=0;i<7;++i){
        auto g=f;
        if(i==0)g.mounted=true;
        if(i==1)g.dodge=.12f;
        if(i==2)g.hop=.4f;
        if(i==3)g.throwing=Throw::CastNet;
        if(i==4)g.school=School::Slinger;
        if(i==5)g.interrupt();
        if(i==6)g.finish(Condition::Immediate);
        auto cue=Cue::actor(g,1,false,0);
        assert(cue.attack==Line::None&&cue.poseScale==1);
    }
}
void breathing(int hz){
    Fighter a,b;b.breath=5;b.trauma.fatigue=1;
    CombatBreath fresh,tired;
    a.start(Swing,.75f,false);b.start(Swing,.75f,false);
    unsigned first=0,second=0;
    for(int i=0;i<4*hz;++i){
        const float dt=1.f/hz;
        a.decay(dt);b.decay(dt);
        a.swing=fmaxf(0,a.swing-dt);b.swing=fmaxf(0,b.swing-dt);
        const auto m=fresh.step(a,dt,.24f),n=tired.step(b,dt,.24f);
        if(i==hz/2)assert(n.frequency>m.frequency&&n.expansion>m.expansion);
        first+=m.exhales;second+=n.exhales;
    }
    assert(first>0&&second>first);
    b.finish(Condition::Immediate);
    auto end=tired.step(b,1.f/hz,1);
    assert(!end.exhales&&!end.expansion);
    std::printf("C11 %d Hz existing breath events %u/%u\n",hz,first,second);
}
}
int main(){
    timing();ownership();
    for(int hz:{30,60,120}){
        Batch b;sweep(hz,b);
        std::printf("C11 %d Hz %d swings %d poses %d recovery peak rate %.3f last %.5f stale %d\n",
            hz,b.swings,b.poses,b.released,b.peakRate,b.last,b.stale);
        collisions(hz);breathing(hz);
    }
    collisions(8);
}
