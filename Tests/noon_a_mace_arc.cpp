#include "../Source/BBAEBIUS/Performance.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace Sand;

int main(){
    float slow=0,back=0;
    int samples=0;
    for(int hz:{30,60,120,240})for(float secs:{0.f,.048f,.235f,.267f,.71f})
    for(float angle:{0.f,1.2f,-2.74f})for(bool high:{true,false}){
        Fighter f;f.weapon=1;f.face=dir(angle);
        f.cut=high?BladeLine::High:BladeLine::Free;
        f.held=high?Light:Heavy;
        V prior{};
        float peak=0,minX=1;
        auto check=[&](bool release){
            auto m=AttackMotion::pose(f,0);
            auto cue=PerformanceCue::actor(f,0,false,0);
            assert(m.line==AttackMotion::Line::Down&&m.clip==13);
            assert(fabsf(m.axis.len()-1)<.0002f&&fabsf(cue.maceAxis.len()-1)<.0002f);
            assert((m.axis-(f.face*cue.maceAxis.x+f.face.right()*cue.maceAxis.y+Up*cue.maceAxis.z)).len()<.0002f);
            if(prior.len()>.9f){
                float arc=acosf(cap(dot(prior,m.axis),-1,1));
                if(release)assert(arc<.001f);
                else slow=fmaxf(slow,hz*arc);
            }
            if(f.swing>0&&f.swing<=.38f+.13799f)assert(cue.maceDraw==0);
            peak=fmaxf(peak,m.draw);minX=fminf(minX,dot(f.face,m.axis));
            prior=m.axis;++samples;
        };
        int lead=int(secs*hz);
        for(int i=1;i<=lead;++i){
            f.charging=cap(1.4f*i/hz);
            if(high)f.chamber=cap(i/(.15f*hz));
            check(false);
        }
        f.start(high?Swing:Smash,f.charging,false,f.cut);
        check(lead>0);
        while(f.swing>0){
            f.swing=fmaxf(0,f.swing-1.f/hz);
            if(f.swing>0)check(false);
        }
        assert(peak>.97f&&minX<-.78f);
        back=fminf(back,minX);
        f.interrupt();
        assert(PerformanceCue::actor(f,0,false,0).maceDraw==0);
    }
    std::printf("%d samples, rear %.3f, speed %.3f rad/s\n",samples,back,slow);
    assert(slow<21);
    Fighter ordinary;ordinary.face={1,0,0};ordinary.weapon=1;ordinary.held=Light;
    ordinary.charging=.5f;ordinary.cut=BladeLine::High;
    for(auto style:{BladeLine::FromRight,BladeLine::LowRight,BladeLine::FromLeft,BladeLine::LowLeft}){
        ordinary.cut=style;assert(!AttackMotion::maceOverhead(ordinary));
        assert(PerformanceCue::actor(ordinary,1,true,.2f).maceDraw==0);
    }
    ordinary.cut=BladeLine::High;ordinary.weapon=0;
    assert(!AttackMotion::maceOverhead(ordinary));
}
