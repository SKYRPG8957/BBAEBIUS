#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>
using namespace Sand;

// Only the outcome is scripted. Advance the actual settlement, shop and
// next-bout code, including its input edge and wait, on every visit.
static void win(Game& g){
    assert(g.phase==Fight&&g.trialOffer()<0);
    g.b.finish(Condition::Incapacitated);
    g.tick(.01f,0);
    assert(g.phase==Reward&&g.purse.paidBout==g.boutId);
    assert(!g.leaveArmory());
    for(int i=0;i<10;++i)g.tick(.1f,0);
}
static Game match(int level){
    Game g;
    g.field=g.playerView=true;
    g.climate.forced=Climate::Winter;
    g.series=Series::Infinite;
    g.level=level;
    g.round();
    assert(g.endless&&!g.finale());
    return g;
}
static void visits(){
    constexpr int at[]={1,3,6,8,11};
    for(int event=0;event<5;++event)for(int option=0;option<3;++option){
        Game g=match(at[event]);
        win(g);
        assert(g.trialOffer()==event);
        const int initial=g.purse.gold;
        assert(!g.chooseTrial(-1)&&!g.chooseTrial(3)&&g.chooseTrial(option));
        assert(g.trialOffer()==-1&&!g.chooseTrial(1)&&!g.chooseTrial(0));
        const int id=option==2?-1:event*2+option;
        assert(g.purse.gold==initial+(id==4?45:0));
        if(option==0){
            assert(g.purse.order(g.boutId,Armorer::Sword,1,g.upgrades));
            assert(g.leaveArmory());
        }else if(option==1)g.tick(.016f,Four|ContinueRun);
        else assert(g.leaveArmory());
        assert(g.phase==Fight&&g.level==at[event]+1&&!g.leaveArmory());
        assert(g.trials.active==id&&!g.chooseTrial(1));
        assert(g.climate.forced==Climate::Winter);
        assert(g.climate.sky==(id==6?Climate::Clear:id==7?Climate::Storm:Climate::Winter));
        assert(id!=6||(!g.climate.water&&!g.climate.ice));
        assert(id!=7||(g.climate.water>0&&g.climate.rain>0));
        const float hp=id==0?112.f:id==1?92.f:id==4?88.f:100.f;
        const float power=(option==0?1.19f:1.f)*(id==0?.92f:id==1?1.12f:1.f);
        assert(std::fabs(g.a.power-power)<.001f&&g.a.hp==g.a.maxHp&&std::fabs(g.a.hp-hp)<.001f);
        const auto base=fixture(g.series,g.level);
        assert(g.b.school==(id==2?School::Thraex:id==3?School::Hoplomachus:base.school));
        assert(g.card.bridge()==(id==8));
        assert(g.a.mounted==(id!=8&&base.mounted()));
        assert(g.a.p.z==(id==8?DeckZ:0));
        const int before=g.purse.gold;
        win(g);
        assert(g.trialBonus==(id==5?120:id==8?65:0));
        assert(g.purse.gold==before+g.purse.earned+g.trialBonus);
        const int paid=g.purse.gold;
        g.settleVictory();
        assert(g.purse.gold==paid);
        assert(g.leaveArmory());
        assert(g.trials.active==-1&&g.trialBonus==0&&g.a.maxHp==100&&!g.card.bridge());
        assert(g.climate.sky==Climate::Winter&&g.b.school==fixture(g.series,g.level).school);
    }
}
static void failures(){
    for(int i=0;i<3;++i){
        auto g=match(6);win(g);assert(g.chooseTrial(1)&&g.leaveArmory());
        if(i==0)g.contact(g.a);
        if(i==1)g.a.hp-=1.f;
        if(i==2){
            const int gold=g.purse.gold;
            g.a.finish(Condition::Incapacitated);g.tick(.02f,0);
            assert(g.phase==Defeat&&g.purse.gold==gold&&g.trialOffer()<0&&!g.chooseTrial(0));
        }else win(g);
        assert(!g.trialBonus);
    }
    auto g=match(6);g.purse.gold=Armorer::MaxGold-1;win(g);
    assert(g.chooseTrial(0)&&g.purse.gold==Armorer::MaxGold);
    g.restart();
    assert(g.boutNumber()==1&&!g.purse.gold&&g.trials.pending==-1&&g.trials.active==-1);
    for(auto s:{Series::Classic,Series::Story}){
        g.selectSeries(s);
        win(g);
        assert(g.trialOffer()<0&&!g.chooseTrial(0));
        assert(g.weaponMultiplier(8)>2.51f&&g.armorReserve(8)==24.f);
    }
    g.selectSeries(Series::Infinite);
    assert(g.weaponMultiplier(5)==1.f+.19f*5.f);
    assert(g.weaponMultiplier(6)>g.weaponMultiplier(5));
    assert(g.weaponMultiplier(30000)<2.34f&&g.armorReserve(10000)<67.f);
    g.endless=false;g.level=FinalRound;g.round();assert(!g.finale());
}
static void longRun(){
    Game g=match(1);
    int counts[5]={},seen=0,last=-1;
    for(int level=1;level<=1200;++level){
        assert(g.boutNumber()==unsigned(level)&&!g.finale()&&g.endless);
        assert(g.b.hp>0&&g.b.hp<=300.f&&g.b.school==fixture(g.series,g.level).school);
        if(level>=10)assert(g.b.rank==5);
        if(level>10)seen|=1<<int(g.b.school);
        win(g);
        int n=g.trialOffer();
        if(n>=0){
            assert(n<5&&n!=last);
            last=n;++counts[n];
            assert(g.chooseTrial(2));
        }
        assert(g.leaveArmory());
    }
    for(int n:counts)assert(n==96);
    assert(seen==126);
    g.level=std::numeric_limits<int>::max();
    g.boutId=std::numeric_limits<unsigned>::max()-1;
    g.round();win(g);
    assert(g.leaveArmory()&&g.boutNumber()==2147483648ULL);
    assert(g.totalWins()==2147483647ULL&&g.wins()==std::numeric_limits<int>::max());
    assert(g.boutId==1&&g.purse.paidBout==0&&g.purse.boughtBout==0);
    win(g);assert(g.leaveArmory()&&g.boutNumber()==2147483649ULL);
    assert(g.totalWins()==2147483648ULL&&g.wins()==std::numeric_limits<int>::max());
}
int main(){
    visits();failures();longRun();
    std::puts("Five optional events x three choices, defeat, repeat settlement, original modes, 1200 bouts, INT_MAX and unsigned wrap passed");
}
