#include "../Source/BBAEBIUS/DuelNerve.h"
#include <cassert>
#include <cstdio>
#include <cmath>
using Brain=Sand::DuelNerve;
using Move=Brain::Move;
static void run(int hz){
    const float dt=1.f/hz;
    Brain b;
    Brain::View v;v.range=2;
    auto pass=[&](float span){
        for(int i=0;i<int(std::round(hz*span));++i)b.step(dt,v);
    };
    auto blow=[&](float power){
        v.hit=power;b.step(dt,v);v.hit=0;
    };
    b.reset(1,7);
    pass(1.2f);assert(b.move==Move::Watch);
    v.guardLoad=.98f;b.step(dt,v);v.guardLoad=0;
    pass(.11f);assert(!b.retreat());
    pass(.15f);assert(b.move==Move::GiveGround);
    const unsigned first=b.changes;
    pass(.22f);assert(b.changes==first);
    v.room=false;b.step(dt,v);assert(b.move==Move::Turn&&b.cornered);
    pass(.6f);assert(!b.withholding());
    v.room=true;
    b.reset(1,5);
    v.health=.69f;blow(.95f);pass(.25f);assert(b.move==Move::Flee);
    v.range=b.limit+.01f;b.step(dt,v);assert(b.move==Move::Turn);
    v.range=1.9f;pass(.54f);assert(!b.withholding());
    b.reset(1,2);
    v.health=.29f;v.ready=false;blow(.72f);pass(.27f);
    assert(b.move==Move::Watch);
    v.ready=true;pass(.05f);assert(b.move==Move::Fold&&b.sink()<.02f);
    pass(.75f);assert(b.sink()>.999f&&b.withholding());
    pass(3.3f);assert(b.sink()>.08f&&b.sink()<.98f);
    pass(.86f);assert(b.move==Move::Watch&&b.sink()==0);
    blow(.5f);pass(.4f);assert(b.move!=Move::Fold);
    b.reset(2,4);assert(b.temper==Brain::Temper::Hot);
    v.health=1;pass(1);assert(b.move==Move::Press&&b.burst==3);
    b.attacked();b.attacked();assert(b.burst==1);
    b.attacked();assert(b.move==Move::Watch&&b.breather>2);
    pass(1.6f);assert(!b.pushing());
    pass(2);assert(b.pushing());
    v.breath=.08f;pass(.05f);assert(!b.pushing());
    v.breath=1;
    b.reset(5,7);pass(.53f);assert(b.move==Move::Bait);
    pass(.22f);v.opening=true;pass(.04f);
    assert(b.move==Move::Riposte&&b.burst==1);
    v.mobile=false;pass(.05f);assert(b.move==Move::Watch);
    v={};v.range=2;
    b.reset(5,0);v.health=.16f;blow(1);pass(.24f);assert(!b.folded&&b.move!=Move::Flee);
    b.reset(1,0);v.health=.13f;blow(1);pass(.26f);
    assert(b.move==Move::Fold);
    v.mobile=false;pass(.1f);assert(b.sink()==0);
    b.reset(1,0);assert(!b.folded&&!b.changes&&b.fear==0);
    printf("%d Hz guarded retreat, escape, corner, yielding, 3 attacks, fatigue and lure OK\n",hz);
}
int main(){for(int hz=30;hz<=240;hz*=2)run(hz);}
