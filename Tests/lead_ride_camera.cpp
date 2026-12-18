#include "../Source/BBAEBIUS/MotionComfort.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

using namespace Sand;

int main(){
    for(int hz:{30,60,120}){
        Game g;
        g.field=true;g.level=4;g.round();
        MotionComfort view;
        const float dt=1.f/hz;
        for(int i=0;i<3;++i)g.mountHit(g.a,{0,1},false,Slash);
        float prior=g.saddleWeight()*75.f;
        assert(prior==75.f&&!g.a.mounted);
        float peak=0;
        for(int i=0;i<hz*2;++i){
            g.advanceHorse(dt);
            const float extra=g.saddleWeight()*75.f;
            assert(extra<=prior&&extra>=0);
            peak=fmaxf(peak,(prior-extra)/dt);
            prior=extra;
            MotionComfort::Input cue;
            cue.yaw=.1f*i;cue.pitch=-.18f;
            cue.mounted=g.saddleWeight();cue.hit=cap(g.mount.startled*1.32f);
            cue.reduction=.67f;
            const auto frame=view.step(dt,cue);
            assert(frame.yaw==cue.yaw&&frame.pitch==cue.pitch);
            assert(frame.localShift.len()<=MotionComfort::MaxShift);
            assert(fabsf(frame.roll)<=MotionComfort::MaxRoll);
            if(i>hz)assert(frame.localShift.len()<.0001f);
        }
        assert(!prior&&peak<269);
        std::printf("Release camera %d Hz, peak %.2f cm/s, no yaw pull\n",hz,peak);
    }
}
