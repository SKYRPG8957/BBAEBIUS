#include "../Source/BBAEBIUS/StandStones.h"
#include <cassert>
#include <cstdio>
using namespace Sand;

static void held(int hz){
    const float dt=1.f/hz;
    const V player=dir(.61f)*114;
    StandStones s,reference;
    const auto expected=*reference.cast(player,73,0);
    assert(!s.prepare({},73,0,.95f));
    assert(s.prepare(player,73,0,.95f));
    assert(!s.prepare(player,74,0,.95f)&&!s.cast(player,77,0));
    assert(!s.serial&&!s.visible(0).serial&&!s.count()&&!s.release());
    const float age=s.act.age;
    s.advanceAct(0);s.advanceAct(1);
    assert(s.act.age==age);
    for(int n=0;n<hz/3;++n)s.advanceAct(dt);
    assert(s.visible(0).serial==1&&!s.count());
    s.cancel();
    assert(!s.visible(0).serial&&!s.serial&&!s.release()&&s.act.slot==-1);
    assert(s.prepare(player,73,0,.95f));
    int sampled=0;
    const int slot=s.act.slot;
    while(s.act.age<0){
        s.advanceAct(dt);
        s.step(dt,{},[](auto&&...){assert(false);});
        assert(!s.serial&&!s.count());
        if(s.act.age<-.80f){assert(!s.visible(slot).serial);continue;}
        const auto& prop=s.visible(slot);
        assert(prop.serial==expected.serial&&prop.model==expected.model);
        assert((prop.rock.p-s.act.pose().centre).len()<.0001f);
        assert(s.act.pose().influence>.999f);
        ++sampled;
    }
    const V palm=s.visible(slot).rock.p;
    const auto* shot=s.release();
    assert(shot&&shot->serial==1&&!s.release()&&s.count()==1);
    assert((shot->rock.p-palm).len()<.0001f&&(shot->rock.p-expected.hand).len()<.0001f);
    assert((shot->rock.v-expected.rock.v).len()<.0001f&&shot->seat==expected.seat);
    assert(&s.visible(slot)==shot&&sampled>hz*.75f);
    s.cancel();
    assert(s.act.slot==slot&&!s.act.held);
    for(int i=0;i<hz;++i)s.advanceAct(dt);
    assert(s.act.slot==-1&&s.count()==1);
    s.reset();
    assert(s.serial==1&&!s.count()&&!s.visible(slot).serial);
    assert(s.prepare(player,78,0,0));
    s.reset();
    assert(s.act.slot==-1&&!s.act.held&&!s.release());
}

int main(){
    for(int hz:{30,60,120,144,240})held(hz);
    std::puts("Rail reservation: prop binding, ownership, cancellation, impulse and release 30-240 Hz");
}
