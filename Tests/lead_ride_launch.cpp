#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

using namespace Sand;

static void flight(int hz,float speed,float lateral){
    const float dt=1.f/hz;
    Game g;
    g.field=true;g.series=Series::Story;g.level=7;g.round();
    g.a.p={};g.a.face=g.a.stride={1,0};g.a.speed=speed;
    auto& foe=g.lanes[0].rival;
    foe.p={1.75f,lateral};foe.face={-1,0};
    g.rideContact(foe);
    const int sequence=foe.trauma.sequence;
    assert(sequence==1&&foe.launch==sequence&&foe.launchHeight()==0);
    const float duration=foe.trauma.contact;
    const float hp=foe.hp;
    float peak=0,landing=0;
    for(int i=0;i<hz*3;++i){
        g.rideContact(foe);
        assert(foe.trauma.sequence==sequence&&foe.hp==hp);
        const float previous=foe.launchHeight();
        foe.decay(dt);
        g.walk(foe,{},dt);
        const float h=foe.launchHeight();
        assert(h>=0&&foe.p.z==0&&fabsf(h-previous)*hz<3.1f);
        if(previous>0&&h==0)landing=float(i+1)/hz;
        peak=fmaxf(peak,h);
    }
    assert(peak>.21f&&peak<.46f&&fabsf(landing-duration)<=dt+.001f);
    assert(foe.freeToAct()&&foe.trauma.sequence==1&&foe.p.y*lateral>0);
    foe.topple(.71f);
    assert(foe.trauma.sequence==2);
    for(int i=0;i<hz;++i){
        foe.decay(dt);assert(foe.launchHeight()==0);
    }
    std::printf("Launch %d Hz speed %.1f m/s peak %.3f m landing %.3f s\n",hz,speed,peak,landing);
}
int main(){
    for(int hz:{30,60,120}){
        flight(hz,10,-.1f);flight(hz,16,.1f);
    }
}
