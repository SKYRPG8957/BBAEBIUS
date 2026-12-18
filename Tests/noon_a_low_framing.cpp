#include "../Source/BBAEBIUS/LowFraming.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <initializer_list>
using namespace Sand;

int main(){
    for(float shoulder:{-1.f,1.f})for(int hz:{24,30,60,120}){
        CombatStep stance;
        LowFraming frame;
        auto sample=[&](float t,float distance=248.f,float angle=0,float prior=0,bool allowed=true){
            return frame.step(stance,t,distance,shoulder,angle,prior,allowed);
        };
        const float dt=1.f/hz;
        assert(sample(dt).across==0);
        stance.phase=CombatStep::Phase::Slide;
        float prev=0;
        for(int i=0;i<hz;++i){
            auto off=sample(dt);
            const float x=off.across*shoulder;
            const float time=(i+1)*dt;
            assert(std::fabs(x-111*(1-(1+21*time)*std::exp(-21*time)))<.00011f);
            assert(x>=prev-.00001f&&x<=111.f&&x-prev<860*dt);
            prev=x;
            assert(off.rise>=0&&off.rise<=31&&off.lower>=0&&off.lower<=13);
            if(time>=.20f)assert(x>102);
        }
        assert(sample(0,110).across*shoulder<50);
        assert(sample(0,485).across*shoulder>110);
        assert(sample(0,248,.7f).across==0);
        assert(sample(0,248,0,160).across==0);
        assert(std::fabs(sample(0,248,0,-68).across*shoulder-43)<.01f);
        assert(sample(-1).across==sample(0).across);
        assert(sample(std::numeric_limits<float>::quiet_NaN()).across==sample(0).across);
        for(int i=0;i<hz;++i){
            const auto o=sample(dt,248,0,0,false);
            assert(o.across*shoulder<=prev+.00001f&&o.across*shoulder>=0);
            prev=o.across*shoulder;
        }
        assert(!prev&&!frame.rate);
        stance={};stance.pose.duck=1;
        for(int i=0;i<hz;++i)sample(dt);
        assert(std::fabs(frame.amount-.91f)<.001f);
        auto cut=sample(dt);
        // Perspective separation at near-melee range. 84 cm base shoulder.
        const float focal=1600.f/(2*std::tan(40*.017453293f));
        const float advance=focal*(1.f/248-1.f/368)*std::fabs(cut.across);
        assert(advance>112.f);
        frame.reset();assert(sample(0).across==0);
        printf("%d Hz shoulder %+.0f hand separation gain %.2f px in rectilinear reference\n",hz,shoulder,advance);
    }
}
