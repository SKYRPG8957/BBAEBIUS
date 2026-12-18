#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstdio>
#include "../Source/BBAEBIUS/Prologue.h"

using Story=Sand::Prologue;
using Event=Story::Event;
using Stage=Story::Stage;

static void playback(int hz,int reason){
    Story flow;
    assert(!flow.start(false,false,false,true)); // pause, retry and equipment
    assert(!flow.start(true,true,false,true));   // help or confirmation
    assert(!flow.start(true,false,true,true));   // automated matches
    assert(!flow.start(true,false,false,false));
    assert(flow.start(true,false,false,true));
    int opens=0,begins=0;
    const float dt=1.f/hz;
    double clock=0;
    for(int i=0;i<hz*88&&flow.active();i++){
        assert(!flow.start(true,false,false,true));
        assert(flow.darkness()>=0&&flow.darkness()<=1);
        if(flow.stage==Stage::Playing){
            if(reason==0&&clock>=82.0)flow.ended=true;
            if(reason==2)flow.failed=true;
            if(reason!=3&&(reason!=4||clock<2.0))clock+=dt;
        }
        const bool skipped=i==0||(reason==1&&clock>=1.2);
        auto event=flow.step(dt,clock,skipped);
        if(event==Event::OpenMovie){
            assert(flow.stage==Stage::Playing);
            opens++;
        }
        if(event==Event::BeginDuel){
            assert(opens==1&&flow.stage==Stage::EnterArena);
            assert(flow.darkness()==1);
            begins++;
        }
    }
    assert(opens==1&&begins==1&&!flow.active());
    if(reason==0)assert(clock>82&&flow.ended);
    if(reason==1)assert(clock<1.4&&!flow.ended);
    assert(flow.failed==(reason>=2));
    assert(flow.step(1,999,true)==Event::NonePending);
    assert(flow.start(true,false,false,true)); // deliberate replay
    assert(!flow.failed&&!flow.ended&&flow.position==0);
}
int main(){
    assert(Story::hit(365,562,1440,810));
    assert(Story::hit(365*2,562*2,2880,1620));
    assert(Story::hit(925,750,2800,1080)); // horizontal offset
    assert(Story::hit(365,697,1440,1080)); // vertical offset
    assert(!Story::hit(365,562,1440,1080));
    assert(!Story::hit(0,0,0,0));
    assert(!Story::hit(167,562,1440,810));
    for(int hz=24;hz<=144;hz+=6)
        for(int reason=0;reason<5;reason++)playback(hz,reason);
    puts("Story input, fades, completion, skip, failure, stalls and replay OK (24-144 Hz).");
}
