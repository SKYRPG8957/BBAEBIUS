#include "../Source/BBAEBIUS/DirectionLive.h"
#include "../Source/BBAEBIUS/PoleHookView.inl"
#define BBAEBIUS_GRIP_TEST
#include "../Source/BBAEBIUS/Armory.inl"
#undef BBAEBIUS_GRIP_TEST
#define BBAEBIUS_POLE_SCENARIO_ONLY
#include "../Source/BBAEBIUS/PoleCheck.inl"
#undef BBAEBIUS_POLE_SCENARIO_ONLY
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
namespace {
using S=FPoleScenario;
using H=PoleHook;
constexpr V Side{0,1,0};
constexpr float dt=1.f/60;
void route(float height){
    S trial;
    Game g;DirectionLive input;
    int reference[S::GroundEnd+1]{};
    V firstPlacement{};
    for(auto mode:{S::GroundDry,S::GroundMiss,S::GroundLift}){
        trial.begin(g,School::Hoplomachus,mode);
        auto& t=trial.run;
        H hook;
        H::Part arm;
        arm.half={.07f,.07f,.23f};arm.id=31;arm.mass=3.8f;arm.site=Arm;
        int placements=0,caught=0;
        for(int n=1;n<=S::GroundEnd;++n){
            int keys=trial.keys(g);
            if(mode==S::GroundDry)reference[n]=keys;
            else assert(reference[n]==keys);
            assert(!(keys&Heavy));
            assert(bool(keys&Light)==(n>=S::GroundReady&&n<S::GroundReady+S::Hold));
            assert(bool(keys&Crouch)==(n>S::Delay&&n<S::GroundReady+S::Hold+50));
            input.input(g,keys,dt,0,0,true);g.tick(dt,keys);
            if(n>=S::Fixture)t.id=arm.id;
            assert(trial.intact(g)&&!g.contacts&&!g.hits);
            V start{};
            if(trial.floorSetup(arm.half,start)){
                ++placements;assert(n==S::Fixture&&n+72<S::GroundReady&&placements==1);
                assert(!trial.floorSetup(arm.half,start));
                if(mode==S::GroundMiss)firstPlacement=start;
                else assert(firstPlacement.x==start.x&&firstPlacement.z==start.z&&
                            firstPlacement.y>start.y+.65f);
                // This native test supplies an already resting box and a
                // synthetic wrist. Only UE owns its fall, grip and release.
                arm.box={V{start.x,start.y,arm.half.y},{1,0,0},Up*(-1),Side};
            }
            V center{},speed{},axis{},across{};
            assert(!trial.launch({},arm.half,9.81f,center,speed,axis,across));
            if(t.placed&&n<=S::GroundReady)t.observe(false,0,0,arm.box.origin.z,arm.bottom());
            if(!H::eligible(g.a))continue;
            const auto& f=g.a;
            assert(f.posture.pose.duck>.99f&&f.move==Thrust);
            H::Sample s;
            s.motion=BladeMount::motion(f,-1,PerformanceCue::actor(f,0,false,0));
            assert(s.motion.line==AttackMotion::Line::Point);
            const auto grip=BladeMount::solve(f,s.motion,false,f.p+V{.46f,.21f,height},f.p+V{.33f,-.23f,height});
            assert(grip.ready);
            s.grip={grip.origin,grip.x,cross(grip.z,grip.x),grip.z};
            s.remaining=f.swing;s.weapon=f.gear.weaponId;s.bout=g.boutId;
            s.mesh=16;s.source=1;s.target=2;s.kit=f.school;s.swing=f.swingSerial;
            if(t.placed){s.parts[0]=arm;s.count=1;}
            const auto tip=grip.world(Up*1.88f);
            trial.measure(s,tip);
            const auto pull=hook.step(s,dt);
            if(pull.caught){
                assert(mode==S::GroundLift&&pull.id==arm.id&&hook.depth>=.008f);
                assert(n>S::GroundReady+S::Hold&&t.rest>=12&&t.low>0);
                ++caught;
            }
        }
        assert(placements==int(mode!=S::GroundDry));
        assert(caught==int(mode==S::GroundLift));
        assert(g.a.swingSerial==1&&trial.at>S::GroundReady+S::Hold);
        // A first touch alone cannot certify a successful in-engine run.
        assert(t.valid()==(mode==S::GroundDry));
        std::printf("floor input mode=%d height=%.2f pilot=%d rest=%d catches=%d\n",
            int(mode),height,trial.at,t.rest,caught);
    }
}
void verdict(){
    S::Trial t;t.mode=S::GroundLift;t.placed=S::Fixture;t.samples=32;t.id=12;t.low=3;
    for(t.age=S::Fixture;t.age<=S::GroundReady;++t.age)t.observe(false,0,0,.07f,0);
    assert(t.rest>=12);
    t.depth=.019f;
    for(t.age=159;t.age<164;++t.age)t.observe(true,1.2f,.33f,.11f,.01f);
    t.observe(false,.8f,.36f,.13f,.03f);
    for(t.age=190;t.age<204;++t.age)t.observe(false,0,0,.07f,0);
    assert(t.valid());
    auto bad=t;bad.depth=.007f;assert(!bad.valid());
    bad=t;bad.rise=.016f;assert(!bad.valid());
    bad=t;bad.rest=11;assert(!bad.valid());
    bad=t;bad.settled=5;assert(!bad.valid());
    bad=t;bad.low=0;assert(!bad.valid());
    bad=t;bad.mode=S::GroundMiss;assert(!bad.valid());
    bad=t;bad.observe(true,2,.7f,.14f,.04f);assert(!bad.valid());
}
}
int main(){
    for(int i=0;i<6;++i)assert(S::select(i,false)==S::select(i,true)&&S::select(i,false)==S::Mode(i%3));
    assert(S::select(6,false)==S::Reset&&S::select(9,true)==S::Reset);
    assert(S::select(6,true)==S::GroundDry&&S::select(7,true)==S::GroundMiss&&S::select(8,true)==S::GroundLift);
    verdict();
    for(float z:{.59f,.71f,.88f})route(z);
}
