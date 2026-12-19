#include "../Source/BBAEBIUS/RivalRhythm.h"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace Sand;

static Game bout(Series series,int level,float distance=1.6f){
    Game g;
    g.series=series;g.level=level;g.field=g.playerView=true;
    g.climate.forced=Climate::Clear;
    g.round();
    g.a.mounted=false;g.a.p={0,0,0};g.b.p={distance,0,0};
    g.a.face={1,0,0};g.b.face={-1,0,0};
    g.think=0;g.roundTime=2;
    g.resetNerve();
    g.practice.random.seed=1;
    return g;
}
static float react(int hz,int n,int action,int expectedZone,bool slip=false){
    auto g=bout(Series::Story,10);
    g.practice.random.seed=slip?1u:512u;
    if(slip)g.b.guard=33;
    for(int i=0;i<n;++i){
        g.a.move=Slash;g.a.target=Leg;
        g.observeMelee(g.a,g.b,-1);
        g.roundTime+=.6f;
    }
    g.a.start(action,1.f,false);
    g.a.target=Head;
    const float dt=1.f/hz;
    const float start=g.roundTime;
    assert(!g.rivalReply(dt,g.distance()));
    const float scheduled=g.practice.readAt-start;
    assert(scheduled>.045f&&scheduled<.16f);
    const unsigned seed=g.practice.random.seed;
    for(int step=1;step<=hz;++step){
        g.roundTime=start+step*dt;
        g.a.swing-=dt;
        if(!g.rivalReply(dt,g.distance()))continue;
        assert(g.roundTime>=g.practice.readAt&&g.roundTime-g.practice.readAt<=dt+.00001f);
        assert(g.practice.replied);
        if(slip)assert(!g.b.block&&g.b.dodge>0&&g.b.breath==86);
        else assert(g.b.block&&g.b.guardZone==expectedZone&&!g.b.dodge);
        g.b.block=false;
        assert(!g.rivalReply(dt,g.distance())&&!g.b.block&&seed==g.practice.random.seed);
        return scheduled;
    }
    assert(false);
    return 0;
}
static void guardPressure(int hz,int level){
    auto g=bout(Series::Infinite,level,level==11?7.1f:2.0f);
    RivalRhythm rhythm;
    int draws=0;
    bool previous=false;
    for(int frame=1;frame<=12*hz;++frame){
        g.tick(1.f/hz,Guard);rhythm.step(g,1.f/hz);
        const bool draw=g.study.feet.drawUntil>g.roundTime;
        if(draw&&!previous)++draws;
        previous=draw;
        if(!g.b.swing)continue;
        assert(g.a.block&&!g.b.finisher);
        if(level==11){
            assert(g.b.throwing==Throw::Stone&&frame>=hz/2);
            for(int i=0;i<hz&&!g.missile.flying();++i)g.tick(1.f/hz,Guard);
            assert(g.missile.flying()&&!g.missile.finisher);
        }else assert(draws>=2&&frame>=6*hz);
        std::printf("%d Hz level %d guard probe %.3f s after %d draws\n",hz,level,float(frame)/hz,draws);
        return;
    }
    assert(false);
}
static void intent(){
    for(unsigned seed=1;seed<=128;++seed){
        auto same=bout(Series::Classic,3);
        same.practice.random.seed=seed*98765u;
        auto held=same;
        held.a.held=Heavy;held.a.charging=1;held.a.target=Head;
        held.prev=Heavy;held.pendingAttack=Heavy;held.bufferedCut=BladeLine::High;
        held.requestedCut=BladeLine::LowRight;
        assert(!held.rivalReply(.02f,1.6f)&&!same.rivalReply(.02f,1.6f));
        assert(held.rivalTurn(1.6f)==same.rivalTurn(1.6f));
        assert(held.b.move==same.b.move&&held.b.block==same.b.block&&
            held.b.cut==same.b.cut&&held.b.target==same.b.target&&held.b.wind==same.b.wind&&
            held.b.swingSerial==same.b.swingSerial&&same.practice.random.seed==held.practice.random.seed);
    }
}
static void shieldRhythm(){
    auto g=bout(Series::Story,1,1.85f);
    g.extendedStory=true;
    g.round();
    assert(g.b.school==School::Secutor);
    g.a.p={0,0,0};g.b.p={1.85f,0,0};
    g.a.move=Slash;g.a.target=Leg;g.think=0;
    const float originalHp=g.b.maxHp,originalPower=g.b.power;
    g.roundTime=1;g.observeMelee(g.a,g.b,-1);
    assert(!g.expectsRepeat());
    g.roundTime=2.2f;g.observeMelee(g.a,g.b,-1);
    assert(!g.expectsRepeat());
    g.roundTime=3.1f;
    assert(g.expectsRepeat()&&!g.a.swing&&!g.a.held);
    assert(dot(g.rivalTravel({},g.distance()),g.b.face)<0);
    assert(g.rivalTurn(g.distance())&&g.b.block&&g.b.guardZone==Leg);
    Game cover=g;
    cover.nerve.enter(DuelNerve::Move::GiveGround,.66f);
    cover.practice.random.seed=1;
    cover.a.start(Slash,1.f,false);
    assert(!cover.rivalReply(.01f,cover.distance())&&!cover.b.parry);
    cover.a.swing=.45f;
    cover.roundTime=cover.practice.readAt;
    assert(cover.rivalReply(.01f,cover.distance())&&cover.b.parry>0);
    assert(cover.nerveDecision(cover.distance())&&cover.b.parry>0);
    cover.nerve.enter(DuelNerve::Move::Flee,1);
    assert(cover.nerveDecision(cover.distance())&&!cover.b.parry&&!cover.b.block);
    g.roundTime=3.6f;
    assert(!g.expectsRepeat());
    g.a.move=Thrust;g.observeMelee(g.a,g.b,-1);
    assert(g.practice.repeats==1&&g.practice.interval==0);
    g.nerve.enter(DuelNerve::Move::Turn,.48f);
    assert(g.nerveDecision(g.distance())&&g.b.block);
    g.b.face=g.a.face;
    assert(g.nerveDecision(g.distance())&&!g.b.block);
    g.b.face=g.a.face*(-1);
    assert(g.nerveDecision(g.distance())&&!g.b.block);
    assert(g.b.maxHp==originalHp&&g.b.power==originalPower);
}
static void constraints(){
    auto g=bout(Series::Story,6);
    g.practice.denied=2;
    assert(g.rivalTurn(1.6f)&&g.study.feint&&g.b.charging>0&&!g.b.swing&&!g.b.swingSerial);
    assert(g.b.breath==100&&g.a.hp==g.a.maxHp&&!g.sounds);
    g.think=0;g.roundTime+=.5f;
    assert(g.rivalTurn(1.6f)&&!g.study.feint&&g.b.charging==0&&g.b.swing&&g.b.breath<100);
    assert(g.b.wind>.23f&&g.b.cool>g.b.swing&&g.b.reach()>=g.distance());
    const V initial=g.b.face;
    g.b.face={0,1,0};
    g.turnRival(initial,.01f);
    assert(dot(g.b.face,initial)>.999f&&g.b.face.y>0);
    g=bout(Series::Story,10);
    g.a.cool=.15f;
    assert(g.rivalTurn(g.distance())&&g.b.finisher&&g.b.swing);
    g=bout(Series::Classic,5);
    g.b.cool=.5f;g.a.cool=.3f;
    assert(g.rivalTurn(g.distance())&&!g.b.swing);
    g=bout(Series::Story,10,2.4f);
    g.b.gear.weaponBroken=true;g.a.cool=.3f;
    assert(g.rivalTurn(g.distance())&&!g.b.swing);
    assert(dot(g.rivalTravel({},g.distance()),g.b.face)>0);
    for(int n=0;n<8;++n){
        g=bout(Series::Story,10);
        switch(n){
            case 0:g.b.root=.6f;break;
            case 1:g.b.ankle=true;break;
            case 2:g.b.legLost=true;break;
            case 3:g.b.trauma.limp=.65f;break;
            case 4:g.b.locked=.4f;break;
            case 5:g.b.breath=18;break;
            case 6:g.b.lung=1;break;
            default:g.practice.nextEvade=g.roundTime+.4f;break;
        }
        assert(!g.stepAside(false)&&!g.b.dodge);
    }
    g=bout(Series::Story,8);
    g.b.p.y=DeckY-.19f;
    assert(g.stepAside(false)&&g.b.dashDir.y<0&&g.b.breath==86);
    assert(!g.stepAside(false));
    g=bout(Series::Story,1);
    g.scriptedOpponent=true;
    assert(!g.liveDuel()&&!g.rivalTurn(1.6f));
    g=bout(Series::Story,7);
    assert(g.card.teams()&&!g.liveDuel());
    g=bout(Series::Classic,1);
    g.a.move=Slash;g.a.target=Leg;g.observeMelee(g.a,g.b,-1);
    assert(g.practice.repeats==1);
    g.roundTime+=4;g.rivalReply(.01f,g.distance());assert(g.practice.repeats==0);
    g.observeMelee(g.a,g.b,-1);
    g.b.gear.shieldBroken=true;g.rivalReply(.01f,g.distance());
    assert(g.practice.repeats==0);
}
int main(){
    intent();constraints();shieldRhythm();
    for(int hz:{30,60,120}){
        const float cold=react(hz,0,Slash,Chest);
        const float learned=react(hz,2,Slash,Leg);
        react(hz,2,Slash,Leg,true);
        const float change=react(hz,2,Thrust,Chest);
        assert(std::fabs(cold-change)<.00001f&&std::fabs(cold-learned-.037f)<.00001f);
        guardPressure(hz,11);guardPressure(hz,13);
    }
    std::puts("Visible attack timing, one decision, gear, leg injury, turn limits and withheld inputs passed");
}
