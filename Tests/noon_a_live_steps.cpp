#include "../Source/BBAEBIUS/DirectionLive.h"
#include <cassert>
#include <cstdio>
#include <cmath>
using namespace Sand;
static Game arena(float water=0.f){
    Game g;
    g.playerView=g.field=true;
    g.climate.forced=water>.25f?Climate::Storm:Climate::Clear;
    g.round();
    g.climate.water=water;
    g.a.p={-5,0};g.b.p={26,0};g.a.face=g.forward();
    g.b.root=99;g.think=99;g.traceMelee=true;
    return g;
}
static void run(Game& g,int hz,float t,int keys){
    for(int i=0;i<int(std::round(t*hz));i++)g.tick(1.f/hz,keys);
}
static void travel(int hz){
    float distances[2]{};
    for(int wet=0;wet<=1;++wet){
        auto g=arena(wet?.93f:0.f);
        run(g,hz,1.1f,Forward);
        assert(g.a.speed>4.25f);
        const V start=g.a.p;
        g.tick(1.f/hz,Forward|Creep|Light);
        assert(g.a.sliding()&&!g.a.dodge&&!g.a.block&&g.a.breath<87);
        run(g,hz,.09f,Forward|Creep|Light);
        run(g,hz,.04f,Forward|Creep);
        assert(g.a.swing>0&&g.a.cut==BladeLine::LowLeft&&g.a.target==Leg);
        assert(g.a.edgeDriven&&!g.hits);
        for(int n=0;n<2*hz&&g.a.posture.busy();n++)g.tick(1.f/hz,Creep);
        distances[wet]=(g.a.p-start).len();
        assert(g.a.posture.abrasions==1-wet);
        assert((g.a.lastScrapedSide!=0)==!wet&&g.a.hp==g.a.maxHp&&!g.a.bleed);
        assert(!g.a.posture.busy()&&!g.a.lowStrike());
        run(g,hz,1.3f,Forward|Creep);
        assert(!g.a.sliding()&&g.a.speed<1.4f);
        g.restart();
        assert(!g.a.posture.busy()&&!g.a.lastScrapedSide&&!g.a.posture.abrasions);
    }
    assert(distances[1]>distances[0]*1.25f);
    auto g=arena();
    run(g,hz,.4f,Crouch);
    assert(g.a.lowStrike()&&!g.a.sliding()&&g.a.posture.pose.drop()>31);
    run(g,hz,.2f,Forward|Crouch|Guard);
    assert(g.a.guardZone==Leg&&g.a.block&&g.a.speed<1.3f);
    run(g,hz,.3f,0);
    assert(!g.a.lowStrike()&&!g.a.block);
    run(g,hz,.14f,Crouch|Light);
    g.tick(1.f/hz,Crouch);
    assert(g.a.swing&&g.a.cut==BladeLine::LowLeft);
    run(g,hz,1.1f,0);
    float peak=0;int launches=0;
    bool air=false;
    for(int n=0;n<2*hz;++n){
        g.tick(1.f/hz,Jump|(n>hz/8&&n<hz/4?Light:0));
        if(g.a.posture.airborne()&&!air)++launches;
        air=g.a.posture.airborne();peak=fmaxf(peak,g.a.launchHeight());
        if(n==hz/3)assert(g.a.swing&&g.a.cut==BladeLine::High);
    }
    assert(launches==1&&peak>.54f&&peak<.72f&&!air&&g.a.launchHeight()==0&&!g.a.posture.busy());
    std::printf("step %dHz dry %.3f wet %.3f peak %.3f, actual held keys and charge OK\n",hz,distances[0],distances[1],peak);
}
int main(){
    for(int hz:{30,60,120})travel(hz);
    auto g=arena();g.card.venue=Venue::Bridge;
    g.a.p={DeckX-.08f,0,DeckZ};g.b.p={-8,0,DeckZ};g.a.speed=6;g.a.stride={1,0};
    run(g,60,.25f,Forward|Creep);
    assert(!g.a.sliding()&&g.a.p.x<=DeckX&&g.a.p.z==DeckZ&&g.a.speed<.01f);
    for(int i=0;i<8;++i){
        auto t=arena();t.a.speed=6;t.a.stride={1,0};
        switch(i){
            case 0:t.a.breath=2;break;
            case 1:t.a.stun=.6f;break;
            case 2:t.a.ankle=true;break;
            case 3:t.a.legLost=true;break;
            case 4:t.a.mounted=true;break;
            case 5:t.a.root=1;break;
            case 6:t.a.hp=0;break;
            case 7:t.a.knock=1;break;
        }
        t.tick(1.f/60,Forward|Creep);assert(!t.a.posture.busy());
        t.tick(1.f/60,Jump);assert(!t.a.posture.busy());
    }
    auto foe=arena();foe.b.p=foe.a.p+V{1.33f,0};
    foe.a.speed=6;foe.a.stride={1,0};
    run(foe,60,.16f,Forward|Creep);
    assert(foe.distance()>=1.039f&&!foe.a.sliding());
    auto cut=arena();
    run(cut,60,1.1f,Forward);
    cut.tick(1.f/60,Forward|Creep);
    assert(cut.a.sliding());
    cut.a.legLost=true;
    cut.tick(1.f/60,Forward|Creep);
    assert(!cut.a.sliding()&&!cut.a.lowStrike()&&cut.a.posture.pose.drop()==0);
    std::puts("rail, opposition, stamina, incapacity and loss of support OK");
}
