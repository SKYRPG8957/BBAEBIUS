#include "../Source/BBAEBIUS/DirectionLive.h"
#include "../Source/BBAEBIUS/PoleHookView.inl"
#define BBAEBIUS_POLE_SCENARIO_ONLY
#include "../Source/BBAEBIUS/PoleCheck.inl"
#undef BBAEBIUS_POLE_SCENARIO_ONLY
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
namespace {
using S=FPoleScenario;
constexpr V Front{1,0,0},Side{0,1,0};
void run(School kit){
    Game g;DirectionLive input;S trial;
    for(auto mode:{S::Dry,S::Miss,S::Lift,S::Reset}){
        trial.begin(g,kit,mode);
        auto& t=trial.run;
        const int duration=mode==S::Reset?5:S::Duration;
        const float dt=1.f/60;
        PoleHook hook;
        const V half={.07f,.07f,.34f};
        V center{},speed{},axis{},across{};
        int staged=0,caught=0;
        for(int n=1;n<=duration;++n){
            int keys=trial.keys(g);
            input.input(g,keys,dt,0,0,true);
            g.tick(dt,keys);
            assert(trial.intact(g)&&!g.contacts&&!g.a.touchSerial&&!g.b.touchSerial);
            if(!PoleHook::eligible(g.a))continue;
            // A synthetic advancing socket only checks the fixture schedule
            // and real admission code. The UE pass must measure its own tip.
            auto motion=AttackMotion::pose(g.a,0);
            PoleHook::Sample s;
            s.motion=motion;s.remaining=g.a.swing;s.weapon=g.a.gear.weaponId;
            s.mesh=11;s.source=1;s.target=2;s.bout=g.boutId;s.swing=g.a.swingSerial;s.kit=kit;
            s.grip={{cap((.472f-s.remaining)*2.8f,0,.35f),0,1.38f},Side,Up,Front};
            FallingBlade::Frame shape;FallingBlade::weapon(shape,kit,false);
            const V tip=PoleHook::world(s.grip,shape.blade.b);
            if(staged){
                center=center+speed*dt-Up*(.5f*9.81f*dt*dt);
                speed=speed-Up*(9.81f*dt);
                auto& arm=s.parts[0];arm.id=17;arm.mass=3.8f;arm.site=Arm;
                arm.box={center,axis,cross(across,axis),across};arm.half=half;arm.velocity=speed;
                s.count=1;
            }
            auto pull=hook.step(s,dt);
            if(pull.caught){++caught;assert(mode==S::Lift&&pull.id==17&&n>staged+1);}
            trial.measure(s,tip);
            if(trial.launch(tip,half,9.81f,center,speed,axis,across)){
                assert(!staged&&mode!=S::Dry&&mode!=S::Reset);
                assert(n==trial.at-S::Advance&&speed.z>0&&speed.z<1);
                assert(!trial.launch(tip,half,9.81f,center,speed,axis,across));
                staged=n;
            }
        }
        std::printf("kit %d mode %d at %d placements %d catches %d\n",int(kit),int(mode),trial.at,staged,caught);
        assert(g.a.swingSerial==unsigned(mode!=S::Reset));
        assert(caught==int(mode==S::Lift));
        if(mode==S::Dry)assert(t.valid()&&trial.at>S::Advance);
        if(mode==S::Lift||mode==S::Miss)assert(staged&&!t.valid());
    }
}
void criteria(){
    S::Trial t;t.mode=S::Lift;t.samples=5;t.id=12;t.placed=50;
    for(t.age=55;t.age<=59;++t.age)t.observe(true,1.4f,.60f,1.3f,1.f);
    t.observe(false,.4f,.61f,1.25f,.9f);
    for(t.age=90;t.age<95;++t.age)t.observe(false,.15f,.25f,.11f,.01f);
    assert(t.valid());
    auto wrong=t;wrong.clean=false;assert(!wrong.valid());
    wrong=t;wrong.handoff=0;assert(!wrong.valid());
    wrong=t;wrong.spin=0;assert(!wrong.valid());
    wrong=t;wrong.bottom=-.08f;assert(!wrong.valid());
    wrong=t;wrong.mode=S::Miss;assert(!wrong.valid());
    t.observe(true,.1f,.01f,.10f,0);assert(!t.valid());
}
}
int main(){
    run(School::Hoplomachus);run(School::Retiarius);criteria();
    std::puts("Pole fixture inputs, synthetic socket calibration, miss controls and verdicts passed");
}
