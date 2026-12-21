#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;

static Game pass(unsigned seed,int rank){
    Game g{};
    g.field=g.liveContacts=true;g.level=rank;g.rng.seed=seed;g.round();
    g.a.p={0,0,0};g.a.face=g.a.stride={1,0,0};
    g.a.mounted=true;g.a.speed=14.f;
    g.b.p={4.6f,0,0};g.b.face={-1,0,0};
    return g;
}
static int charge(unsigned seed,int rank,float hz,int blocked=0){
    auto g=pass(seed,rank);
    if(blocked==1)g.b.root=1;
    if(blocked==2)g.b.breath=12;
    if(blocked==3)g.b.legLost=true;
    if(blocked==4)g.a.stride={-1,0,0};
    if(blocked==5)g.opening=1;
    if(blocked==6)g.b.trauma.fatigue=.9f;
    if(blocked==7){g.b.p.y=119.85f;g.a.p.y=g.b.p.y;}
    const float initial=g.b.breath;
    for(int tick=0;tick<hz*3;tick++){
        g.plan.respond(g,1.f/hz,g.distance());
        g.b.dodge=0;
    }
    assert(g.plan.evades<=1&&g.b.breath==initial-g.plan.evades*14);
    if(g.plan.evades){
        assert(fabsf(g.b.dashDir.y)>.94f);
        if(blocked==7)assert(g.b.dashDir.y<0);
    }
    return g.plan.evades;
}
static int brace(unsigned seed,int rank,float hz,int target){
    auto g=pass(seed,rank);
    g.a.p.x=2.8f;
    g.a.speed=0;g.a.target=target;g.a.charging=.51f;
    g.a.connected=true; // Prior hit. The next wind-up has not committed.
    for(int tick=0;tick<hz*.57f;tick++){
        g.plan.respond(g,1.f/hz,g.distance());
        if(tick<hz*.15f)assert(!g.b.block);
    }
    assert(g.observer.confidence(g.roundTime)==0);
    assert(g.plan.braces==0||g.b.block);
    return g.plan.braces;
}

int main(){
    for(float rate:{30,60,120}){
        int avoided=0,tired=0,novice=0,veteran=0;
        for(unsigned i=1;i<=100;i++){
            unsigned seed=i*4177;
            avoided+=charge(seed,4,rate);
            tired+=charge(seed,4,rate,6);
            assert(!charge(seed,1,rate));
            assert(charge(seed,4,rate,7)==charge(seed,4,rate));
            for(int bad=1;bad<=5;bad++)assert(!charge(seed,4,rate,bad));
            novice+=brace(seed,1,rate,Head);
            veteran+=brace(seed,5,rate,Leg);
            assert(brace(seed,3,rate,Head)==brace(seed,3,rate,Chest));
        }
        assert(avoided>30&&avoided<88&&tired<avoided);
        assert(veteran>novice+25);
        std::printf("tactics %.0f Hz, charge 4th %d/100, tired %d, guards 1st %d 5th %d\n",
                    rate,avoided,tired,novice,veteran);
    }
    Game g=pass(56,4);
    assert(g.b.longWeapon()&&g.b.spear&&!g.b.mounted&&Game::weaponId(g.b)==2);
    g.b.start(Thrust,.1f,true);
    assert(g.b.reach()>3);
    g.b.interrupt();g.b.disarmed=true;g.b.start(Thrust,.1f,true);
    assert(g.b.move==Bash&&!g.b.longWeapon()&&g.b.reach()<1.6f);
    g.level=5;g.round();
    assert(!g.b.longWeapon()&&!g.plan.evades&&!g.plan.braces&&!g.plan.replies);
}
