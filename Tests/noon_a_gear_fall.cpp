#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
int main(){
    for(auto school:{School::Hoplomachus,School::Retiarius,School::Open,School::Thraex})
    for(bool broken:{false,true})for(bool hero:{false,true}){
        Game g;g.field=true;
        auto& f=hero?g.a:g.b;
        auto& t=hero?g.b:g.a;
        f.school=school;g.equipGear(f,hero?1:2);
        f.gear.weaponBroken=broken;
        f.move=Net;
        f.topple(.84f);
        t.block=true;t.parry=.2f;t.gear.shieldBroken=true;
        Contact edge;
        edge.time=.48f;edge.velocity=8;edge.closing=5;edge.blade=.85f;
        edge.zone=Chest;edge.point=t.p+Up;edge.normal=t.face;edge.shield=true;
        assert(!g.fallHit(f,t,edge));
        edge.shield=false;
        assert(g.fallHit(f,t,edge));
        const auto& event=t.touch(t.touchSerial);
        const bool pole=school==School::Hoplomachus||school==School::Retiarius;
        const int expected=pole?(broken?Swing:Thrust):Slash;
        assert(event.action==expected&&!event.guarded&&t.hp<t.maxHp);
        if(broken&&pole)assert(!t.lung&&!t.bleed);
        assert(!g.fallHit(f,t,edge));
    }
    std::puts("16 falling contacts preserve one event and reject stale shield or detached point.");
}
