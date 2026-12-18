#include "../Source/BBAEBIUS/Terraces.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <limits>

using namespace Sand;
using R=Spectacle::Reaction;
using Event=Spectacle::Event;
namespace {
struct Trial {
    Game g;
    Spectacle crowd;
    float dt;
    unsigned cursor=0;
    explicit Trial(int hz):dt(1.f/hz){
        g.field=g.playerView=true;g.restart();
        g.a.p=dir(.72f)*114;g.b.p=g.a.p+V{0,1.8f};
        g.a.face={0,1,0};g.b.face={0,-1,0};
    }
    void advance(int frames=1){
        while(frames-->0){
            g.roundTime+=dt;
            crowd.step(g,dt,false);
            g.clearAudioEvents();
        }
    }
    void score(){
        ++g.hits;g.impact=.52f;g.b.lastZone=Arm;g.b.lastSide=1;g.contact(g.b);advance();
    }
    Event pop(R kind){
        Event e;const unsigned last=cursor;
        assert(crowd.next(cursor,e)&&cursor>last&&e.serial==cursor&&e.bout==g.boutId);
        assert(e.kind==kind&&bool(e.line)==(e.kind==R::King));
        assert(e.strength>0&&e.strength<=1);
        return e;
    }
    void quiet(){
        Event e;
        assert(!crowd.next(cursor,e));
    }
};
void timed(int hz){
    Trial t(hz);auto& s=t.crowd;auto& g=t.g;
    const unsigned seed=g.rng.seed,fx=g.effects.seed;
    const auto before=g.a;
    t.advance(7*hz-1);t.quiet();
    t.advance(3);
    const auto jeer=t.pop(R::Jeer);
    assert(std::abs(jeer.at-7)<2.1f/hz&&s.boo>.9f);
    t.advance(hz*7);
    const auto shot=t.pop(R::Stone),land=t.pop(R::Landing),urge=t.pop(R::King);
    t.quiet();
    assert(shot.at>10.45f&&shot.at<10.55f&&shot.point.z>4.4f);
    assert(shot.at<land.at&&land.at<urge.at&&land.point.z<.001f);
    assert(urge.at>13.95f&&urge.at<14.05f&&std::strlen(urge.line)>12);
    assert(s.activeStones==1&&s.stones.shots[0].landed);
    assert(g.a.hp==before.hp&&g.a.stun==before.stun&&g.a.breath==before.breath&&!g.hurtHero&&!g.hurtRival);
    assert(g.effects.seed==fx&&g.rng.seed==seed&&!g.contacts&&!g.a.bleed);
    unsigned second=0;Event replay;
    for(int i=0;i<4;++i)assert(s.next(second,replay));
    assert(replay.serial==urge.serial&&replay.line==urge.line&&!s.next(second,replay));
    t.advance(5*hz);t.quiet();
    const V rest=s.stones.shots[0].rock.p;
    for(int i=0;i<100;++i)s.step(g,.1f,false);
    assert((s.stones.shots[0].rock.p-rest).len()==0);t.quiet();
    g.phase=Defeat;
    t.advance();t.pop(R::Defeat);assert(!s.activeStones&&!s.thrown);
    t.advance(hz*2);t.quiet();
    g.round();t.advance();t.quiet();
    assert(!s.thrown&&s.event.kind==R::None&&!s.activeStones);
    std::printf("Stand %dHz jeer %.3f throw %.3f impact %.3f king %.3f\n",hz,jeer.at,shot.at,land.at,urge.at);
}
void interrupted(){
    Trial t(60);auto& s=t.crowd;auto& g=t.g;
    g.b.p={-55,0};t.advance(60*22);t.quiet();
    g.b.p=g.a.p+V{0,2};t.advance(120);
    g.b.p={-55,0}; // fleeing after engaging does not restart first approach
    t.advance(240);
    g.sounds=Clash;g.blocks=1;t.advance();
    t.advance(60*6);t.quiet();
    g.roundTime+=6;s.step(g,6,false);
    s.step(g,std::numeric_limits<float>::infinity(),false);t.quiet();
    for(int n=0;n<180;++n)s.step(g,0,false);
    t.quiet();
    g.a.knock=.3f;t.advance(60*6);t.quiet();
    g.a.knock=0;g.sounds=Whoosh;t.advance(67);t.pop(R::Jeer);
    s.step(g,.01f,true);t.quiet();assert(!s.activeStones&&!s.boo);
    g.entry.reset(true);t.advance(60*15);t.quiet();
    g.entry.reset(false);
    g.b.p=g.a.p+V{0,2};
    for(int i=0;i<900;++i){g.roundTime+=t.dt;s.step(g,t.dt,false,false);}
    t.quiet();assert(s.since==0);
    t.advance(60*11);t.pop(R::Jeer);t.pop(R::Stone);assert(s.activeStones==1);
    g.roundTime=.05f;s.step(g,t.dt,false);t.quiet();assert(!s.activeStones);
    g.phase=Reward;t.advance();t.pop(R::Victory);assert(s.thrown==76);
    t.advance(60*23);t.quiet();assert(!s.activeStones);
}
void successful(){
    Trial t(60);auto& s=t.crowd;auto& g=t.g;
    t.advance();
    ++g.roundParries;t.advance();assert(s.thrown==23);
    t.advance(28);t.score();
    const auto counter=t.pop(R::Counter);
    assert(counter.zone==Arm&&counter.side==1&&s.thrown==23&&s.cheer==1);
    t.advance(48);t.score();t.quiet();
    t.advance(48);t.score();t.pop(R::Streak);assert(s.thrown==35&&s.cheer>=.97f);
    t.advance(20);t.score();g.contact(g.a);t.advance();
    t.score();t.score();t.quiet();
    t.advance(60*3);t.score();t.quiet();
    g.phase=Champion;t.advance();t.pop(R::Victory);
    assert(s.thrown==35+76);
    g.phase=Reward;t.advance(90);t.quiet();
    t.crowd.step(g,.01f,true);
    assert(!s.thrown&&!s.activeFlowers&&s.event.kind==R::None);
}
void windup(int hz){
    for(int action=0;action<6;++action){
        Trial t(hz);auto& s=t.crowd;auto& g=t.g;
        t.advance(hz*10);
        t.pop(R::Jeer);t.quiet();
        assert(!s.activeStones&&s.stones.act.held&&s.stones.visible(0).serial);
        switch(action){
        case 0: ++g.roundParries;break;
        case 1: g.a.knock=.3f;break;
        case 2: g.a.p=dir(1.4f)*114.f;break;
        case 3: g.a.p={};break;
        case 4: g.phase=Defeat;break;
        case 5: g.restart();break;
        }
        t.advance();
        assert(!s.stones.act.held&&!s.stones.visible(0).serial&&!s.stones.serial);
        if(action==4)t.pop(R::Defeat);
        t.advance(hz);t.quiet();
        assert(!s.activeStones);
    }
}
void roses(int hz){
    Trial t(hz);auto& s=t.crowd;auto& g=t.g;
    t.advance();
    g.phase=Reward;
    int first=0;
    for(int n=0;n<hz*6;++n){
        const int prior=s.salute.next;
        t.advance();
        assert(s.salute.next-prior<=1);
        first+=s.salute.next!=prior;
        assert(s.launched<=76&&s.thrown==76&&s.activeFlowers<=76);
        if(n==hz/2)assert(first>=9);
    }
    assert(first==11&&s.launched==76);
    bool spent[AudienceSeats::Front]{};
    int total=0;
    for(int slot=0;slot<s.MaxFlowers;++slot){
        const V hand=s.stems[slot].hand;
        if(!hand.z)continue;
        const int id=(int(std::round(atan2f(hand.y,hand.x)*AudienceSeats::Front/Tau))+AudienceSeats::Front)%AudienceSeats::Front;
        assert(AudienceSeats::open(id)&&!spent[id]);
        spent[id]=true;++total;
    }
    assert(total==76);
    for(int i=0;i<first;++i)assert(spent[s.salute.first[i].seat]);
    t.pop(R::Victory);t.quiet();
    g.restart();t.advance();
    assert(!s.thrown&&!s.salute.count&&!s.salute.active);
}
void repetition(){
    Trial t(30);auto& g=t.g;auto& s=t.crowd;
    g.a.p={};g.b.p={1.5f,0,0}; // central duel never spawns overhead stones
    const char* lines[4]{};
    int calls=0;
    for(int n=0;n<30*136;++n){
        t.advance();
        Event e;
        while(s.next(t.cursor,e)){
            assert(e.kind==R::Jeer||e.kind==R::King);
            if(e.kind==R::King){
                assert(calls<4&&e.line);
                for(int i=0;i<calls;++i)assert(std::strcmp(e.line,lines[i])!=0);
                lines[calls++]=e.line;
            }
        }
    }
    assert(calls==4&&!s.activeStones);
    for(int i=0;i<60;++i)t.score();
    unsigned n=0;Event e;
    while(s.next(t.cursor,e)){assert(e.kind==R::Streak);++n;}
    assert(n==Spectacle::History);
    const auto retained=s.available;
    const auto beforeLaunch=s.sequence;
    s.launch(0,1,3,g.a.p,{});
    assert(s.available==retained&&s.sequence==beforeLaunch);
    const auto prior=s.event.serial;
    g.restart();g.a.p={};g.b.p={1.6f,0,0};t.advance(220);
    assert(t.pop(R::Jeer).serial>prior);
}
}
int main(){
    for(int hz:{30,60,120,144,240}){timed(hz);windup(hz);roses(hz);}
    interrupted();successful();repetition();
    std::puts("Stand: scenes, gate, approach, actual exchanges, independent consumers, ring, 4 lines and reset passed");
}
