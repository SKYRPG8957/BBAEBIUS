#include "../Source/BBAEBIUS/Performance.h"
#include "../Source/BBAEBIUS/Footing.h"
#define BBAEBIUS_STRIDE_TEST
#include "../Source/BBAEBIUS/CastMotion.cpp"
#include <cassert>
#include <cstdio>
using namespace Sand;

int main(){
    unsigned checked=0;
    for(int hz:{30,60,120,240})for(float facing:{0.f,-2.27f,1.18f})for(int arm:{0,1}){
        Fighter f;f.weapon=1;f.held=Heavy;f.face=dir(facing);f.cut=BladeLine::High;
        f.rightArmInjury=float(arm);
        float prior=0;
        for(int i=1;i<=hz/2;++i){
            f.charging=1.4f*i/hz;f.chamber=cap(i/(.15f*hz));
            auto cue=PerformanceCue::actor(f,0,false,0);
            const auto lift=MaceReach::sample(cue);
            assert(lift.lift>=prior&&lift.lift<=1&&lift.twist>=0&&lift.twist<.5f);
            assert(lift.lean<=0&&lift.lean>-.14f);
            assert(lift.wrist.y>=38&&lift.wrist.y<=51);
            assert(fabsf(lift.axis.len()-1)<.0001f);
            if(i>=hz*.235f){
                assert(lift.lift>.999f&&lift.wrist.z>=172&&lift.axis.x<-.80f);
                // Sample the shaft at 2.5cm intervals against a head envelope.
                for(int j=0;j<=38;++j){
                    const auto handle=lift.wrist+lift.axis*(2.5f*j);
                    assert(handle.y>30&&handle.z>168);
                }
            }
            ++checked;prior=lift.lift;
        }
        f.start(Smash,f.charging,false,BladeLine::High);
        for(;f.swing>0;f.swing-=1.f/hz){
            const auto q=PerformanceCue::actor(f,0,false,0);
            auto lift=MaceReach::sample(q);
            assert(lift.lift<=prior+.0001f);
            if(f.swing<=AttackMotion::ContactAt+.137f)assert(lift.lift==0);
            prior=lift.lift;
        }
    }
    PerformanceCue bad;
    bad.maceDraw=1;bad.maceAxis={1,0,0};assert(!MaceReach::sample(bad).lift);
    bad.attack=AttackMotion::Line::Down;bad.crawlStrike=true;assert(!MaceReach::sample(bad).lift);
    bad.crawlStrike=false;bad.maceAxis={};assert(!MaceReach::sample(bad).lift);
    std::printf("Overhand wrist positions %u checked, no carry into contact\n",checked);
}
