#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
static Game encounter(){
    Game game{};
    game.field=game.liveContacts=true;game.round();
    game.a.p={0,0,0};game.b.p={1.65f,0,0};
    game.b.skill=1;
    game.observer.beginRound(42,0,0);
    return game;
}

static void attack(Game& g,float t){
    g.a.target=Leg;g.roundTime=t;g.a.start(Thrust,.24f,false);
    g.strike(g.a,g.b,.27f);
    assert(g.a.observed);
    g.a.interrupt();
}
static void defend(Game& g,float t,bool avoid){
    g.roundTime=t;
    g.a.block=!avoid;g.a.dodge=avoid?.3f:0;
    g.b.start(Slash,0,true);
    Contact hit;hit.time=.5f;hit.bone=13;hit.shield=!avoid;hit.zone=Arm;
    auto before=g.a.guard;
    g.resolve(g.b,g.a,&hit);
    assert(g.b.connected&&g.a.hp==100&&(avoid?g.a.guard==before:g.a.guard<before));
    g.resolve(g.b,g.a,&hit);
    g.b.interrupt();g.b.cool=0;
}
int main(){
    auto g=encounter();
    for(int i=0;i<8;++i){
        g.roundTime=i+.1f;g.a.start(Slash,.5f,false);
        g.strike(g.a,g.b,.04f);g.a.interrupt();
        assert(!g.a.observed&&g.observer.confidence(g.roundTime)==0);
        g.a.dodge=.18f;g.b.start(Thrust,0,true);
        g.b.p={5,0,0};g.resolve(g.b,g.a);
        assert(!g.b.connected&&g.observer.confidence(g.roundTime)==0);
        g.b.interrupt();
    }
    g=encounter();
    for(int i=1;i<=6;++i)attack(g,float(i));
    g.roundTime=6.2f;
    assert(g.observer.confidence(g.roundTime)==1);
    assert(!g.adapt(4));
    g.b.severed=true;assert(!g.adapt(1.5f));g.b.severed=false;
    g.b.guard=3;assert(!g.adapt(1.5f));g.b.guard=100;
    g.think=0;g.update(.01f,0);
    assert(g.b.block&&g.b.guardTime>0&&g.b.guardZone==Leg&&!g.b.parry);
    assert(g.switched==1&&!g.feints);
    g.round();
    assert(g.observer.confidence(6.3f)==0&&!g.switched);
    for(bool avoid:{false,true}){
        g=encounter();
        for(int i=1;i<=6;++i)defend(g,float(i),avoid);
        g.roundTime=6.3f;
        g.b.cool=.05f;assert(!g.adapt(1.5f));g.b.cool=0;
        g.b.disarmed=true;assert(!g.adapt(1.5f));g.b.disarmed=false;
        g.think=0;g.update(.01f,0);
        assert(g.feints==1&&g.b.feint>0&&!g.b.swing&&!g.b.block&&!g.b.freeToAct());
        auto previous=g.b.swingId;
        float peak=0;
        for(int i=0;i<46;++i){
            g.update(.01f,0);
            peak=fmaxf(peak,g.b.feintWeight());
            assert(g.a.hp==100&&!g.b.swing&&g.b.swingId==previous&&!(g.sounds&Whoosh));
        }
        assert(peak>.999f&&g.b.feint<.0001f);
        g.b.interrupt();assert(!g.b.feint&&!g.b.guardTime);
        g.a.mounted=true;g.update(.01f,0);
        assert(g.observer.confidence(g.roundTime)==0);
    }
    puts("B1 combat integration: cancelled attacks, missed dodges, shield placement and harmless feint OK");
}
