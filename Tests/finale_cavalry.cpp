#include "../Source/BBAEBIUS/Saddle.h"
#include <cassert>
#include <cstdio>
#include <cmath>
using namespace Sand;
static Game arena(int n,Series mode=Series::Story){
    Game g;
    g.extendedStory=g.field=g.playerView=true;
    g.series=mode;g.level=n;g.mountedContact=&resolveMounted;g.horsePairContact=&RidePair::clearance;
    g.climate.forced=Climate::Clear;
    g.round();return g;
}
static void testFall(){
    for(int n:{7,12}){
        Game g=arena(n);
        assert(g.a.mounted&&g.b.mounted&&g.enemyHorseVisible());
        auto id=g.b.slot;
        if(n==7)g.pickRival(true);
        assert(id==g.b.slot);
        Saddle sa,sb;
        sa.step(g,.01f,0);sb.step(g,.01f,0,true);
        assert(sa.drive.mounted&&sb.drive.mounted);
        g.b.block=g.b.canBlock();
        if(g.b.canBlock())assert(!g.mountHit(g.b,{1,0},true,Slash));
        assert(g.opposing.hits==0);
        g.b.block=false;
        float hp=g.b.hp;
        for(int i=1;i<=3;++i){
            assert(g.mountHit(g.b,{1,0},true,Slash));
            assert(g.opposing.hits==i&&g.b.hp==hp&&!g.mount.hits);
            assert(g.b.mounted==(i!=3));
        }
        assert(g.opposing.fled&&!g.mount.fled&&g.b.knock&&g.enemyHorseVisible());
        assert(g.mountHit(g.b,{1,0},true,Slash)&&g.opposing.hits==3);
        V at=g.enemyPark;
        for(int i=0;i<200;++i)g.tick(.01f,0);
        assert((at-g.enemyPark).len()>1&&g.enemyPark.len()<g.radius());
        assert(!g.b.mounted&&!g.mountHit(g.b,{1,0},true,Slash));
        if(n==7){g.pickRival(true);assert(g.b.slot!=id&&!g.b.mounted);}
        g.level=8;g.round();
        assert(!g.a.mounted&&!g.b.mounted&&!g.horseVisible()&&!g.enemyHorseVisible()&&!g.opposing.hits);
    }
}
static void passes(){
    for(int hz:{30,60,120})for(int weather:{0,1,2})for(int run=0;run<3;++run){
        auto g=arena(12);g.climate.forced=weather;g.round();
        float peak=0,best=100,worst=0;
        for(int i=0;i<22*hz&&g.phase==Fight;++i){
            if(run==1)g.trackEnemy();
            const int keys=run==2&&i==0?Ride:run==1&&g.distance()>3?Forward:0;
            V before=g.b.face;
            g.tick(1.f/hz,keys);
            peak=fmaxf(peak,g.b.speed);
            best=fminf(best,g.distance());
            if(g.b.mounted){
                assert((before-g.b.face).len()<4.f/hz);
                if(g.a.mounted)worst=fminf(worst,RidePair::gap(g.a,g.b));
            }
            assert(std::isfinite(g.b.p.x)&&g.b.p.len()<g.radius()+.05f);
        }
        std::printf("passes %d %d %d peak %.2f near %.2f gap %.4f swings %u hits %d hp %.2f\n",
            hz,weather,run,peak,best,worst,g.b.swingSerial,g.mount.hits,g.a.hp);
        std::fflush(stdout);
        assert(peak>4&&best<3.9f&&worst>-.035f&&g.b.swingSerial);
        if(!run)assert(g.mount.fled&&g.mount.hits==3);
        if(run==2)assert(g.a.hp<g.a.maxHp);
    }
}
static void schedule(){
    auto g=arena(1,Series::Infinite);
    g.climate.forced=-1;
    int counts[12]={};
    for(int i=1;i<=200;++i){
        g.level=i;g.round();
        assert(g.b.mounted==g.a.mounted);
        assert(!g.card.bridge()||!g.b.mounted);
        assert(!g.finale());
        if(g.circuit.bill==Game::Bill::Tempest)assert(g.climate.sky==Climate::Storm);
        ++counts[int(g.circuit.bill)];
        if(g.circuit.bill==Game::Bill::Sprint)g.roundTime=33;
        g.b.finish(Condition::Incapacitated);
        if(g.card.teams())for(auto& x:g.lanes)x.rival.finish(Condition::Incapacitated);
        g.tick(.01f,0);
        assert(g.phase==Reward);
        if(g.circuit.bill==Game::Bill::Sprint)assert(!g.circuit.paid);
        if(g.circuit.bill==Game::Bill::Champion)assert(g.circuit.paid==150);
        const int received=g.purse.gold;g.settleVictory();assert(g.purse.gold==received);
    }
    for(int i=1;i<=10;++i)assert(counts[i]==20);
    for(int i=0;i<10;++i){
        g.level=5;g.trials.pending=i;g.round();
        if(i==8||i==9)assert(!g.b.mounted&&g.card.bridge()==(i==8)&&!g.circuit.bounty);
        if(i==2||i==3)assert(g.b.school==(i==2?School::Thraex:School::Hoplomachus));
    }
}
static void champion(){
    for(int i=0;i<3;++i){
        auto g=arena(10,Series::Infinite);
        g.b.finish(Condition::Incapacitated);g.tick(.01f,0);
        assert(g.trialOffer()==5&&g.chooseTrial(i)&&!g.chooseTrial(1));
        g.nextBout();
        assert(g.trials.discipline==(i==2?0:i+1)&&g.trials.through==20);
        assert(g.laurel(g.a,g.b,Thrust,Chest)==1.f);
        g.roundTime=1;g.recordLaurel(g.b,Slash,Chest,1.f);
        assert(g.laurel(g.b,g.a,Thrust,Chest)==1.f);
        assert(g.laurel(g.a,g.b,Slash,Chest)==1.f);
        assert(g.laurel(g.a,g.b,Thrust,Chest)==(i==1?1.18f:1.f));
        g.opening=1.2f;g.roundTime=2;
        assert(g.laurel(g.a,g.b,Slash,Leg)==(i==0?1.28f:i==1?1.18f:1.f));
        g.opening=0;g.roundTime=3.3f;
        assert(g.laurel(g.a,g.b,Thrust,Chest)==1.f);
        g.level=20;g.round();assert(g.trials.discipline==(i==2?0:i+1));
        g.nextBout();assert(!g.trials.discipline);
    }
}
static void pointWork(){
    for(float d:{1.1f,1.9f,2.3f}){
        auto g=arena(18);
        auto& a=g.a;auto& b=g.b;
        a.school=School::Hoplomachus;a.fittings.hand=1;
        a.p={};a.face={1,0,0};b.p={d,0,0};b.face={-1,0,0};
        b.block=false;
        a.start(Thrust,.46f,false,BladeLine::Point);
        a.swing=.39f;g.strike(a,b,.02f);
        assert(b.touchSerial==1);
        const auto& hit=b.touch(1);
        assert(hit.action==(d<1.65f?Swing:Thrust));
        if(d<1.65f)assert(b.hp<b.maxHp);
        else assert(b.hp==b.maxHp&&b.armorWear(hit.zone,hit.right)>0&&hit.depth==0);
    }
    auto g=arena(17);
    g.a.school=School::Hoplomachus;
    g.a.p={};g.b.p={1.89f,0,0};g.a.face={1,0,0};g.b.face={-1,0,0};
    g.practice.record(1.f,true,Thrust,Chest,.4f,false);
    g.roundTime=1.4f;assert(!g.expectsRepeat());
    g.practice.record(1.8f,true,Thrust,Chest,.4f,false);
    g.roundTime=2.32f;assert(g.expectsRepeat());
    g.think=0;g.a.cool=.11f;
    assert(g.rivalTurn(g.distance())&&g.b.block&&!g.b.swing);
    g.practice.record(2.4f,true,Slash,Arm,.4f,false);
    assert(!g.expectsRepeat());
    auto s=arena(6);s.think=0;s.a.broken=.3f;
    s.a.p={};s.b.p={1.24f,0,0};
    assert(s.rivalTurn(s.distance())&&s.b.move==Bash&&s.b.swing>0);
}
int main(){pointWork();testFall();schedule();champion();passes();std::puts("Cavalry and circuit OK");}
