#include "../Source/BBAEBIUS/FootTrip.h"
#include <cassert>
#include <cstdio>

namespace {
using namespace Sand;
struct Rig {
#define BBAEBIUS_TRIP_REVIEW_ONLY
#include "../Source/BBAEBIUS/FootTripCheck.inl"
#undef BBAEBIUS_TRIP_REVIEW_ONLY
    Game g;
    FootTrip sensor;
    FootTrip::Frame view;
};
enum class Mode { Nominal, Missing, Stuck, Hung, Other, Harm, Replaced };
void caseRun(Rig& rig,int index,Mode mode){
    constexpr float dt=1.f/60;
    auto& g=rig.g;
    auto& trial=rig.TripReview;
    float speed=0,x=.85f;
    int signals=0;
    for(int i=0;i<Rig::FTripReview::Span;++i){
        const int keys=trial.keys(g,rig.sensor,index,i);
        g.tick(dt,keys);
        assert(g.phase==Fight&&g.card.bridge()==bool(index&2));
        assert((keys&Forward)==0||i>=Rig::FTripReview::Start);
        const float floor=g.card.bridge()?DeckZ:0;
        rig.view={};
        if(i>=75&&mode!=Mode::Missing){
            const float z=floor+(mode==Mode::Hung?.32f:0);
            x+=speed*dt;speed=fmaxf(0,speed-dt*5.f);
            auto& arm=rig.view.pieces[mode==Mode::Other?int(!trial.owner)*FootTrip::Parts:trial.slot];
            arm={mode==Mode::Replaced&&i>=212?77u:55u,{{x,-.22f,z+.07f},{x,.22f,z+.07f},.07f},z,3.8f};
        }
        auto& foot=rig.view.poses[0];
        foot.id=17;foot.root=g.a.p;foot.balance=g.a.p+V{.085f,0,.99f};
        for(int side=0;side<2;++side){
            V b=g.a.p+V{side?-.18f:.12f,side?.117f:-.117f,0};
            foot.sole[side]={b+V{-.019f,0,.0435f},b+V{.1305f,0,.039f},.045f};
            foot.load[side]=side?.44f:.18f;
        }
        rig.sensor.step(g,rig.view,dt,[&](const FootTrip::Event& e){
            ++signals;
            assert(e.part==trial.slot&&e.reaction==FootTrip::Reaction::Fall);
            // Only a fixture for testing the pass/fail observer. In UE
            // this movement must be observed from the real Chaos body.
            if(mode!=Mode::Stuck)speed=e.momentum.x/3.8f;
            if(mode==Mode::Harm)++g.a.touchSerial;
        });
        trial.observe(g,rig.sensor,i);
    }
    assert(trial.passed()==(mode==Mode::Nominal));
    if(mode==Mode::Nominal){
        auto twice=trial;
        ++twice.contacts;assert(!twice.passed());
        twice=trial;twice.travel=.008f;assert(!twice.passed());
    }
    if(mode==Mode::Missing||mode==Mode::Hung||mode==Mode::Other)
        assert(!trial.ready&&!signals);
    else{
        assert(signals==1&&trial.ready&&trial.down&&trial.rose>trial.first);
        assert(mode!=Mode::Replaced||!trial.fall);
        assert(mode!=Mode::Stuck||trial.travel==0);
        assert(mode!=Mode::Harm||!trial.clean);
    }
}
}
int main(){
    Rig rig;
    for(int n=0;n<4;++n)caseRun(rig,n,Mode::Nominal);
    for(auto mode:{Mode::Missing,Mode::Stuck,Mode::Hung,Mode::Other,Mode::Harm,Mode::Replaced})
        for(int n=0;n<4;++n)caseRun(rig,n,mode);
    std::puts("FootTripCheck: 4 nominal fixture paths and 24 rejected cases. No engine run.");
}
