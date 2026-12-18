#include "../Source/BBAEBIUS/BodyReaction.h"
#include "../Source/BBAEBIUS/ContactDrops.h"
#include <cstdlib>
#include <cmath>
#include <cstdio>
#include <initializer_list>

#define CHECK(x) do {if(!(x)){std::fprintf(stderr,"%d: %s\n",__LINE__,#x);std::abort();}} while(false)
using namespace Sand;

static void reactions(int hz,int who){
    Game game;
    Fighter& f=who?game.b:game.a;
    const float dt=1.f/hz;
    f.skill=.85f;
    const auto healthy=BodyReaction::derive(f,0,0);
    CHECK(healthy.active && healthy.shieldArm && !healthy.oneLeg);
    f.push=f.face.right();
    f.lastZone=Head;
    auto right=BodyReaction::derive(f,0,.36f);
    f.push=f.push*(-1);
    auto left=BodyReaction::derive(f,0,.36f);
    CHECK(right.chestRoll<0&&left.chestRoll>0&&right.head>healthy.head);
    f.hp=f.maxHp=200;
    f.receive(Slash,Arm,1,1);
    CHECK(!f.severed);
    f.receive(Slash,Arm,1,1);
    CHECK(f.severed && !f.block && f.bleed>0);
    f.topple(.83f);
    bool braced=false;
    for(int i=0;i<3*hz;++i){
        f.decay(dt);
        auto response=BodyReaction::derive(f,i*dt,0);
        CHECK(!response.shieldArm && response.braceLeft==0);
        if(response.braceRight>.1f)braced=true;
    }
    auto cold=BodyReaction::derive(f,3,0);
    CHECK(braced && f.warmth<100 && cold.drop>healthy.drop);
    CHECK(cold.braceRight==0 && cold.shake!=0);
    game.round();
    f.skill=.78f;
    f.hp=f.maxHp=200;
    f.receive(Slash,Leg,1,1);f.receive(Slash,Leg,1,1);
    CHECK(f.legLost && f.hop>0);
    float peak=0;
    for(int i=0;i<3*hz;++i){
        f.decay(dt);
        auto response=BodyReaction::derive(f,i*dt,0);
        CHECK(response.oneLeg==(f.hop>0&&!f.knock));
        if(!response.oneLeg)CHECK(response.hop==0);
        peak=fmaxf(peak,response.hop);
    }
    CHECK(peak>.97f && f.prone());
    f.receive(Slash,Leg,1,1);f.receive(Slash,Leg,1,1);
    CHECK(f.bothLegsLost&&!BodyReaction::derive(f,4,0).oneLeg);
    game.round();
    f.receive(Thrust,Chest,1,1);
    CHECK(f.lung>0);
    auto hurt=BodyReaction::derive(f,0,0);
    CHECK(hurt.breathing>healthy.breathing&&hurt.chestPitch>healthy.chestPitch);
    for(int i=0;i<14*hz&&f.hp>0;++i)f.decay(dt);
    CHECK(!f.hp&&!BodyReaction::derive(f,14,0).active);
    game.round();
    f.start(Slash,0,false);
    for(int n=0;n<3;++n)f.receive(Slash,Head,1,1);
    CHECK(f.headLost && !f.swing && !f.block && !f.hp);
    auto ended=BodyReaction::derive(f,15,.36f);
    CHECK(!ended.active&&!ended.shake&&!ended.breathing&&!ended.hop);
    game.round();
    CHECK(BodyReaction::derive(f,0,0).active&&!f.legLost&&!f.severed);
}

static void woundTrace(){
    Game g;
    ContactDrops stains;
    g.a.bleed=8;g.a.severed=true;
    g.b.bleed=5;g.b.legLost=true;g.b.hop=2;
    g.tick(1.f/60,0);
    const V right={2,3,1.23f},left={-1,1,.72f};
    const unsigned seed=g.rng.seed;
    stains.frame(g,right,left,1.f/60,0);
    CHECK(stains.cursor==2 && g.rng.seed==seed);
    int aligned=0;
    for(auto& d:g.dust)if(d.life>0 && d.type==1){
        CHECK(d.dripOwner==0);
        CHECK((d.p-right).len()<.001f||(d.p-left).len()<.001f);
        ++aligned;
    }
    CHECK(aligned==2);
    stains.frame(g,{}, {},.6f,0);
    CHECK(stains.cursor==2&&stains.marks[0].age>0);
    Mesh visuals;
    stains.draw(visuals,g);
    CHECK(visuals.size>54);
    for(int i=0;i<visuals.size;++i)CHECK(std::isfinite(visuals.data[i].p.len()));
    g.climate.rain=1;
    stains.frame(g,{}, {},3.1f,0);
    CHECK(stains.marks[0].life==0);
    g.round();
    stains.frame(g,{}, {},.01f,0);
    CHECK(stains.cursor==0);
}

int main(){
    woundTrace();
    for(int hz:{30,60,120})for(int i:{0,1})reactions(hz,i);
    std::puts("Both fighters: mirrored hit, bracing, cold, hop/second leg, breathing, collapse, stop and restart passed");
}
