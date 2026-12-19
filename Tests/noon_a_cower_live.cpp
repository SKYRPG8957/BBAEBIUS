#include "../Source/BBAEBIUS/RivalRhythm.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace Sand;
using NerveMove=DuelNerve::Move;

static Game duel(int level=1){
    Game g;
    g.field=g.playerView=g.extendedStory=true;
    g.series=Series::Story;g.level=level;g.climate.forced=Climate::Clear;
    g.round();
    g.a.p={0,0,g.a.p.z};g.b.p={1.92f,0,g.b.p.z};
    return g;
}
static void clear(const Fighter& f){
    const auto& p=f.posture.pose;
    assert(!p.duck&&!p.cower&&!p.drop()&&!p.back()&&!p.lean());
}
static void fallenWill(Game& g){
    g.nerve.enter(NerveMove::Fold,3.35f);
    g.nerve.age=.8f;
    g.readNerve(1.f/60,{-1,0,0},g.distance());
    assert(g.b.posture.pose.drop()>52&&g.b.posture.pose.duck==1);
    assert(g.nerveDecision(g.distance())&&!g.b.block&&!g.b.parry);
}
static void exchange(int hz){
    auto g=duel();
    g.b.hp=g.b.maxHp*.30f;
    const int money=g.purse.gold;
    g.b.receive(Slash,Chest,.9f,.67f);
    const unsigned touch=g.b.touchSerial;
    int held=0;
    bool rising=false,back=false;
    float lo=100,hi=0;
    for(int i=0;i<6*hz;++i){
        g.tick(1.f/hz,0);
        const auto& p=g.b.posture.pose;
        assert(g.phase==Fight&&g.purse.gold==money&&g.b.hp>0);
        assert(!g.a.posture.pose.cower);
        if(g.nerve.move==NerveMove::Fold){
            assert(g.b.touchSerial==touch&&!g.b.prone()&&!g.b.block&&!g.b.parry&&!g.b.swing);
            assert(p.duck==g.nerve.sink()&&p.bend()==p.duck);
            assert(!p.slide&&!p.land&&!p.jump&&!g.b.posture.busy());
            if(p.duck==1){
                ++held;lo=fminf(lo,p.drop());hi=fmaxf(hi,p.drop());
                assert(p.cower>=.939f&&p.cower<=1&&g.b.speed<.02f);
            }else if(held&&p.duck<.8f)rising=true;
        }else{
            clear(g.b);
            if(rising&&g.nerve.move==NerveMove::Turn)back=true;
        }
    }
    assert(held>hz*2&&lo>=52.67f&&hi>53.98f&&rising&&back);
    printf("%d Hz live Fold %.3f s at %.2f..%.2f cm drop, recovered\n",hz,float(held)/hz,lo,hi);
}

int main(){
    setbuf(stdout,nullptr);
    for(int hz:{30,60,120})exchange(hz);
    for(int stop=0;stop<9;++stop){
        auto g=duel();
        fallenWill(g);
        switch(stop){
        case 0:g.scriptedOpponent=true;break;
        case 1:g.b.mounted=true;break;
        case 2:g.a.mounted=true;break;
        case 3:g.b.ankle=true;break;
        case 4:g.b.knock=.5f;break;
        case 5:g.b.legLost=true;break;
        case 6:g.handOver=.3f;break;
        case 7:g.resetNerve();break;
        case 8:g.round();break;
        }
        if(stop<7)g.readNerve(1.f/60,{-1,0,0},g.distance());
        clear(g.b);
    }
    {
        auto g=duel(7);
        assert(g.card.teams());
        g.a.mounted=g.b.mounted=false;
        fallenWill(g);
        const int old=g.b.slot;
        g.swapFocus(g.lanes[0]);
        g.readNerve(1.f/60,{-1,0,0},g.distance());
        assert(g.b.slot!=old&&g.lanes[0].rival.slot==old);
        clear(g.b);clear(g.lanes[0].rival);
    }
    {
        auto g=duel();
        fallenWill(g);
        auto& f=g.b;
        const auto hits=f.touchSerial;
        const int gold=g.purse.gold;
        assert(f.receive(Thrust,Chest,.75f,.68f)>0);
        assert(f.touchSerial==hits+1&&g.purse.gold==gold);
        f.hp=0;g.tick(1.f/60,0);
        const int paid=g.purse.gold;
        clear(f);assert(g.phase==Reward&&paid>gold);
        for(int i=0;i<90;++i)g.tick(1.f/60,0);
        assert(g.purse.gold==paid&&f.touchSerial==hits+1);
    }
    puts("PASS interrupts, focus swap, one new contact, one reward");
}
