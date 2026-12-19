// Reuse the real shield adapter, deterministic task queue and component
// stand-ins from the measured-contact suite. Its standalone main has an
// implicit return, so suppress only the renamed entry point's return warning.
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wreturn-type"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#elif defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable:4716)
#endif
#define main mp52_shield_main
#include "shield_break_view.cpp"
#undef main
#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#elif defined(_MSC_VER)
#pragma warning(pop)
#endif

namespace {
void posture(int type,bool small,bool replaceTouch){
    const auto kit=small?School::Hoplomachus:School::Open;
    Fixture f(kit);
    Mesh m;
    ArenaForge::board(m,kit,ArenaKit::pack(type,small?2:0),false);
    f.View.Capture(m,f.Shield,kit);
    ShieldHull shape;
    shape.fit(m);
    f.Ground.Hull.clear();
    for(auto p:shape.points)f.Ground.Hull.Add(WorldPoint(p));
    f.Attacker.equip(5,2,11,1);
    auto tick=[&](){f.View.Step(f.Ground,f.Defender,f.Drop,f.Guard,true);};
    tick();
    assert(Queue.empty()&&!f.View.Count());
    unsigned swing=0;
    int stages=0;
    while(!f.Guard.shieldBroken){
        assert(++swing<=15);
        assert(f.Attacker.stanceBlock(f.Guard,swing,GearStress::Weapon::Mace,type%6,1,1,1));
        const int sector=type%6;
        f.Defender.note(sector<2?(sector?Chest:Head):sector<4?Arm:Leg,Slash,sector==3||sector==5,false,.85f).guarded=true;
        if(replaceTouch&&f.Guard.shieldBroken)f.Defender.note(Chest,Thrust,false,false,.6f);
        tick();tick();
        if(!Queue.empty()){
            ++stages;
            assert(Queue.size()==1);
            complete();tick();tick();
        }
        assert(!f.Guard.shieldBroken||f.Ground.Launches==1);
        if(!f.Guard.shieldBroken)assert(!f.Ground.Launches&&f.Owner.visible()==1);
    }
    assert(stages>=2&&stages<=3);
    assert(f.View.Count()==2&&f.Owner.visible()==2&&f.Owner.bodies()==2);
    for(int i=0;i<120;++i)tick();
    assert(f.View.Count()==2&&f.Ground.Launches==1&&Queue.empty());
    f.Guard.equip(6,1,21,12);tick();tick();
    assert(!f.View.Count()&&!f.Ground.Released&&f.Owner.visible()==1&&!f.Owner.bodies());
}
void joiningLate(){
    Fixture f;
    // Fixture's constructor steps once with the old board. A joining
    // viewer has only captured the issued board, with no earlier Step.
    Mesh m;
    ArenaForge::board(m,School::Open,ArenaKit::pack(1,0),false);
    f.View.Capture(m,f.Shield,School::Open);
    f.Guard.shieldWear=1;f.Guard.shieldBroken=true;
    for(int i=0;i<4;++i)f.View.Step(f.Ground,f.Defender,f.Drop,f.Guard,true);
    assert(!f.Ground.Launches&&!f.View.Count()&&!f.Owner.visible()&&Queue.empty());
}
}
int main(){
    for(int type=0;type<ArenaKit::Count;++type)for(bool light:{false,true})
        for(bool lostTouch:{false,true})posture(type,light,lostTouch);
    joiningLate();
    std::puts("MP53 shield posture: 28 live fractures, one release each, late replay suppressed");
}
