#include "../Source/BBAEBIUS/WoundResponse.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;

static WoundMark hit(float alignment, Move action, float protection, float force, bool right) {
    WoundResponse trace;
    trace.reset(27);
    Fighter f;
    Contact c;
    c.time=.4f;c.zone=Arm;c.bone=right?6:13;c.right=right;
    c.point={-.03f,right?.059f:-.059f,.017f};
    c.normal={0,right?1.f:-1.f,0};
    c.relative=c.normal*(-11.f*alignment)+Up*(11.f*sqrtf(1-alignment*alignment));
    const auto m=trace.record(27,1,f,c,action,force,protection);
    assert(m.layer==WoundLayer::Automatic);
    assert(m.valid()&&m.serial==1&&m.action==action);
    assert(fabsf(m.incidence-alignment)<.00001f);
    assert((m.relative-c.relative).len()==0&&m.right==right&&m.bone==c.bone);
    assert(fabsf(dot(m.tangent,m.normal))<.00001f);
    if(alignment<1)assert(dot(m.tangent,Up)>.999f);
    assert(m.depth==m.severity&&m.pressure()>0&&m.pressure()<=1);
    assert(f.hp==100&&f.bleed==0&&!f.touchSerial);
    return m;
}

int main() {
    for(bool right:{false,true})for(Move action:{Swing,Smash,Thrust}) {
        const auto heavy=hit(1,action,0,1,right);
        const auto sloping=hit(.55f,action,0,1,right);
        const auto protectedHit=hit(1,action,.75f,1,right);
        const auto light=hit(1,action,0,.45f,right);
        assert(heavy.kind==(action==Thrust?WoundKind::Puncture:WoundKind::Bruise));
        assert(heavy.pressure()>sloping.pressure()&&heavy.pressure()>protectedHit.pressure());
        assert(heavy.pressure()>light.pressure());
        Fighter actor;
        auto& current=actor.note(Arm,action,right,false,.91f);
        current.depth=.29f;
        auto fitted=heavy.resolved(actor);
        assert(fitted.depth==current.depth&&fitted.pressure()<heavy.pressure());
        current.guarded=true;assert(heavy.resolved(actor).depth==1);
        current.guarded=false;current.parried=true;assert(heavy.resolved(actor).depth==1);
        current.parried=false;current.right=!right;assert(heavy.resolved(actor).depth==1);
        current.right=right;current.action=Slash;assert(heavy.resolved(actor).depth==1);
        for(unsigned i=0;i<Fighter::TouchCount;++i)
            actor.note(Arm,action,right,false,.55f).depth=.12f;
        assert(heavy.resolved(actor).depth==1&&fitted.depth==.29f);
        assert(actor.hp==100&&actor.bleed==0&&!actor.severed);
    }
    assert(hit(.09f,Thrust,0,1,false).kind==WoundKind::Graze);
    std::puts("Angle, depth, protection, strength, arm side, guard and history wrap OK");
}
