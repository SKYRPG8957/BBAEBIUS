// Analytic tip vs. stationary capsule. Vary the instant of closest approach
// within a frame without changing the contact depth or relative velocity.
#include "Duel.h"
#include <cstdio>
#include <initializer_list>
using namespace Sand;
int main(){
    int failures=0;
    for(int hz:{24,30,60,120,240}){
        float dt=1.f/hz, speed=12.f;
        int misses=0,positive=0,late=0;
        for(float origin:{0.f,105.f}){
            for(float depth:{-.0005f,.0005f,.002f})for(int n=0;n<100;n++){
                float x=origin+.09f-depth;
                Segment target{{x,0,.04f},{x,0,.40f},.065f};
                auto blade=[&](float y){return Segment{{origin-1,y,.16f},{origin,y,.16f},.025f};};
                float nearTime=.10f+.8f*(n+.5f)/100;
                float start=-speed*dt*nearTime;
                Contact hit;
                bool found=sweepPair(blade(start),blade(start+speed*dt),target,target,dt,hit);
                if(depth<0){
                    if(found)++positive;
                    continue;
                }
                if(!found){++misses;continue;}
                float expected=fmaxf(0,nearTime*dt-sqrtf(.09f*.09f-sq(x-origin))/speed);
                if(fabsf(expected-dt*hit.time)>.00006f||hit.blade<.999f)++late;
            }
        }
        printf("%3d Hz misses=%d/400 false=%d/200 time_or_point=%d\n",hz,misses,positive,late);
        failures+=misses+positive+late;
    }
    return failures>0;
}
