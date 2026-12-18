#include "../Source/BBAEBIUS/ImpactRoute.h"
#include <cassert>
#include <cstdio>
#include <utility>

using namespace Sand;
using R=ImpactRoute;
using S=R::Surface;
struct Gear {
    bool accepted=true;
    float rim=0,ring=.7f,crack=.8f,scrape=.2f,recoil=.5f;
    bool shieldBroke=false,weaponBroke=false;
};
int main(){
    Game g;g.field=g.playerView=true;g.restart();
    R route;R::Panels p;
    assert(!route.read(g,p).size);
    g.a.block=g.b.block=true;g.b.parry=.12f;
    g.a.receive(Thrust,Chest,1,.56f,true);
    g.b.receive(Slash,Arm,1,.72f,true);
    g.swishes=g.contacts=g.blocks=3;
    Gear wood,steel;steel.weaponBroke=true;
    assert(p.set(g,g.a,S::Wood,wood));
    assert(p.set(g,g.b,S::Metal,steel));
    const auto both=route.read(g,p);
    assert(both.size==2&&both.block&&!both.hit);
    assert(both.events[0].surface==S::Wood&&!both.events[0].parry);
    assert(both.events[1].surface==S::Metal&&both.events[1].parry&&both.events[1].breaks());
    assert(!route.read(g,p).size);
    g.clearAudioEvents();
    g.b.block=false;g.b.armor=.32f;
    g.b.receive(Slash,Chest,1,.68f,false);
    auto& t=g.b.touches[g.b.touchSerial%Fighter::TouchCount];
    t.measured.time=.22f;t.measured.point={1.1f,.52f,1.13f};
    t.measured.relative={0,9,0};t.measured.velocity=9;t.measured.closing=1.1f;
    const auto soft=R::describe(1,g.b,t,{},0);
    t.measured.closing=9;
    g.b.receive(Swing,Leg,.7f,.58f,false);
    g.contacts=2;
    const auto strikes=route.read(g,p);
    const auto& plate=strikes.events[0];const auto& leg=strikes.events[1];
    assert(strikes.size==2&&strikes.hit&&!strikes.block);
    assert(plate.surface==S::Armor&&!plate.breaks()&&(plate.point-t.measured.point).len()==0);
    assert(plate.force>soft.force&&soft.slide>.8f&&plate.slide<.01f);
    assert(leg.surface==S::Flesh&&leg.heavy);
    g.clearAudioEvents();g.swishes=1;g.a.swingSerial++;
    const auto miss=route.read(g,p);
    assert(miss.size==1&&!miss.hit&&miss.events[0].surface==S::Air);
    assert(!route.read(g,p).size);
    g.clearAudioEvents();
    g.card.venue=Venue::Teams;g.card.school=School::Murmillo;g.prepareCard();
    route.reset();route.read(g,p);
    auto& other=g.lanes[1].rival;
    for(int n=0;n<7;++n)other.note(Arm,Slash,true,false,.4f);
    assert(!p.set(g,other,S::Wood,wood,1));
    const auto serial=other.touchSerial;
    assert(p.set(g,other,S::Flesh,steel,serial));
    std::swap(g.b,other);
    const auto swapped=route.read(g,p);
    assert(swapped.size==4&&swapped.events[3].serial==serial&&swapped.events[3].breaks());
    assert(swapped.events[3].body==1+g.b.slot&&!route.read(g,p).size);
    const unsigned prior=g.boutId;
    g.restart();assert(g.boutId!=prior&&!route.read(g,p).size);
    g.b.note(Chest,Smash,false,false,1);
    assert(!route.read(g,p).events[0].breaks());
    std::puts("Impact route: opposite guards, slope, protection, misses, team slots, four substeps and restart");
}
