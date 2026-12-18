#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

using namespace Sand;

static Game bout(Series series=Series::Classic,int level=4){
    Game g;
    g.playerView=g.field=true;g.series=series;g.level=level;
    g.climate.forced=Climate::Clear;g.round();
    g.a.p={};g.a.face={1,0};g.yaw=g.horseYaw=0;
    g.b.p={2,0};g.b.face={-1,0};g.b.root=99;g.think=99;
    return g;
}
static void swing(Game& g,Fighter& f,Fighter& t,int act=Slash){
    f.target=Head;f.start(act,.44f,&f!=&g.a);
    f.swing=.385f;g.strike(f,t,.01f);
    g.strike(f,t,.01f);  // advancing the same swing must never double the hit
}
static float damage(bool mounted,float speed,V stride){
    Game g=bout();
    g.a.mounted=mounted;g.a.speed=speed;g.a.stride=stride;
    const float before=g.b.hp;
    swing(g,g.a,g.b);
    return before-g.b.hp;
}
static void reception(int hz){
    const float dt=1.f/hz;
    Game g=bout();
    const unsigned original=g.boutId;
    g.a.block=true;
    swing(g,g.b,g.a);
    assert(g.a.guard<100&&g.mount.hits==0);
    g.a.block=false;
    g.b.p={4,0};
    swing(g,g.b,g.a);
    g.b.p={2,0};g.b.face={1,0};
    swing(g,g.b,g.a);
    assert(!g.mount.hits);
    g.b.face={-1,0};g.a.dodge=.3f;
    swing(g,g.b,g.a);g.a.dodge=0;
    assert(!g.mount.hits);
    for(int i=1;i<=3;++i){
        g.tick(dt,0);
        swing(g,g.b,g.a,Smash);
        assert(g.mount.hits==i&&g.a.hp==100&&g.a.bleed==0&&!g.a.bluntContact);
        assert(!g.hurtHero&&!g.a.trauma.evidence&&!g.a.lastZone);
        for(float injury:g.a.injury)assert(!injury);
        assert(g.a.mounted==(i<3)&&g.horseUnlocked()==(i<3));
        assert(g.horseVisible()&&g.mount.fled==(i==3));
        assert(g.a.trauma.sequence==(i==3));
    }
    // A simultaneous blow is still against the departing horse.
    swing(g,g.b,g.a);assert(g.a.hp==100&&g.mount.hits==3);
    g.b.interrupt();g.b.p={-4,2};g.think=99;
    const V origin=g.parked;
    float weight=g.saddleWeight();
    for(int i=0;i<18*hz;++i){
        V before=g.parked;
        g.tick(dt,i%2?Ride:0);
        assert(!g.a.mounted&&g.mount.hits==3&&g.a.hp==100&&!g.horseUnlocked());
        assert(g.horseVisible()&&g.parked.len()<=g.radius()+.001f);
        assert((g.parked-before).len()<=dt*12.01f);
        assert(g.saddleWeight()<=weight+.0001f);
        weight=g.saddleWeight();
    }
    assert(weight==0&&g.parkedHorse&&g.horseSpeed()==0&&(g.parked-origin).len()>90);
    assert(g.a.freeToAct()&&g.a.trauma.sequence==1);
    g.b.p=g.a.p+V{1.8f,0};g.b.face={-1,0};
    swing(g,g.b,g.a);
    assert(g.a.hp<100&&g.hurtHero==1&&g.mount.hits==3&&!g.a.mounted);
    g.round();
    assert(g.boutId!=original&&g.a.mounted&&g.horseUnlocked()&&!g.mount.hits&&!g.mount.fled);
}
static void select(){
    Game g=bout(Series::Story,7);
    assert(!g.focused&&g.b.slot==0);
    g.b.p={2.84f,0};
    Fighter& rival=g.lanes[0].rival;
    Fighter& ally=g.lanes[0].ally;
    rival.p={1.91f,.3f};ally.p={1.1f,0};
    g.lanes[1].rival.p={-1,0};
    g.lanes[2].rival.p={1,0};g.lanes[2].rival.hp=0;
    g.lanes[3].rival.p={.25f,1.7f};
    swing(g,g.a,g.b,Thrust);
    assert(g.b.slot==0&&g.focusChanges==0&&!g.focused);
    assert(ally.hp==ally.maxHp&&g.b.hp==g.b.maxHp&&rival.hp<rival.maxHp);
    assert(g.hits==1&&g.hurtRival==1&&!g.hurtHero);
    assert(g.lanes[1].rival.hp==g.lanes[1].rival.maxHp);
    g.a.mounted=false;
    const float hp=rival.hp;
    swing(g,g.a,g.b,Thrust);
    assert(rival.hp==hp&&g.hits==1);
    g.a.mounted=true;rival.p={8,0};g.b.p={7,0};
    swing(g,g.a,g.b);
    assert(rival.hp==hp&&g.hits==1);
}
struct Result {float distance,top,loss;};
static Result charge(int hz,float lateral,int key){
    Game g=bout();
    g.b.p={12,lateral};
    const V initial=g.b.p;
    float peak=0,lo=0;
    int first=-1;
    for(int i=0;i<6*hz;++i){
        g.tick(1.f/hz,first<0?key:0);
        if(!i)assert(g.a.speed<1.3f);
        if(g.b.trauma.falling()&&first<0)first=i;
        peak=fmaxf(peak,g.b.launchHeight());
        lo=fmaxf(lo,g.b.trauma.low);
        assert(g.b.hp>0&&g.hurtRival<=1&&g.b.trauma.sequence<=1);
    }
    if(key==Forward&&lateral==0){
        assert(first>0&&peak>.09f&&lo>.97f&&g.b.launchHeight()==0&&!g.b.trauma.falling());
        assert(g.hits==1&&g.hurtRival==1&&g.b.p.x>initial.x+1.25f);
    }else assert(first<0&&g.b.hp==g.b.maxHp&&!peak&&!g.hits);
    return {(g.b.p-initial).len(),peak,g.b.maxHp-g.b.hp};
}
int main(){
    select();
    const float foot=damage(false,0,{}),seated=damage(true,0,{}),fast=damage(true,15,{1,0});
    assert(foot>0&&seated>foot&&fast>seated&&damage(true,15,{-1,0})==seated);
    Result prior{};
    for(int hz:{30,60,120}){
        reception(hz);
        const Result r=charge(hz,0,Forward);
        charge(hz,.58f,Forward);charge(hz,0,Forward|Creep);
        if(prior.loss){
            assert(fabsf(prior.distance-r.distance)<.15f&&fabsf(prior.loss-r.loss)<.25f);
            assert(fabsf(prior.top-r.top)<.02f);
        }
        prior=r;
        std::printf("ride %d Hz, weapon %.2f / %.2f / %.2f, charge %.2f m, lift %.2f m, damage %.2f\n",
                    hz,foot,seated,fast,r.distance,r.top,r.loss);
    }
}
