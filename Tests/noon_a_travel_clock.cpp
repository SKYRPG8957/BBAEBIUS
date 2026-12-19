#include "../Source/BBAEBIUS/RivalRhythm.h"
#include <cassert>
#include <cstdio>
using namespace Sand;
static Game initial(bool first){
    Game g;
    g.playerView=g.field=g.requestEntry=true;
    g.climate.forced=Climate::Clear;
    g.series=Series::Classic;g.round();g.firstView=first;
    g.b.root=g.think=95;
    return g;
}
static void sample(bool first,int hz,int action,float drift=0){
    auto g=initial(first);
    for(int k=0;k<178;++k)g.tick(1.f/60,Forward);
    assert(g.entry.entered);
    float dt=1.f/hz+drift;
    for(int k=0;k<3;++k)g.tick(dt,Forward);
    float speed=g.a.speed;
    const float origin=g.a.p.x;
    g.tick(dt,Forward|action);
    bool ok=action==Jump?g.a.posture.airborne():g.a.sliding();
    for(int k=1;k<hz;++k)g.tick(1.f/hz,Forward|action);
    const float distance=g.a.p.x-origin;
    assert(speed>6.40f&&speed<6.47f&&ok);
    if(action==Jump)assert(distance>4.72f&&distance<4.94f);
    else assert(distance>1.93f&&distance<2.16f);
    assert(!g.a.posture.airborne()&&!g.a.sliding());
    printf("camera %d %d Hz speed %.3f %s %.3f m\n",first,hz,speed,action==Jump?"jump":"slide",distance);
}
int main(){
    setbuf(stdout,nullptr);
    for(bool first:{false,true})for(int key:{Jump,Creep}){
        for(int hz:{15,18,24,30,45,60,90,120})sample(first,hz,key);
        for(float shift:{-.0000007f,.0000007f,.0000017f})sample(first,30,key,shift);
    }
    auto g=initial(false);
    const float start=g.time;
    for(int k=0;k<1500;++k)g.tick(1.f/30,0);
    assert(fabsf(g.time-start-50.f)<.01f);
}
