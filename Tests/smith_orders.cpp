#include "../Source/BBAEBIUS/RunSave.h"
#include "../Source/BBAEBIUS/CampaignLoadout.h"
#include <cassert>
#include <cstdio>
using namespace Sand;
using namespace Sand::Shop;
using A=Armorer;
using R=A::Result;
static void checkReceipts(){
    A p;int levels[]={0,0,7};p.settle(11,3,false);p.gold=780;
    const auto initial=p.offer(11,A::Mace,3);
    auto submit=[&](A::Offer o,int roll){return p.commission(o,levels,roll);};
    auto order=[&](){return p.offer(11,A::Mace,3);};
    auto forged=initial;forged.price=1;
    assert(submit(forged,0)==R::Refused&&p.gold==780);
    assert(submit(initial,99)==R::Bought&&p.gold==680&&p.weapon==A::Mace);
    assert(submit(initial,40)==R::Refused&&p.gold==680);
    assert(submit(order(),99)==R::Tempered&&p.gold==580);
    auto first=order();assert(first.tier==2&&first.fee==25&&first.success==85);
    assert(submit(first,85)==R::Failed&&p.gold==555);
    assert(p.weapon==A::Mace&&levels[0]==2&&p.model(A::Mace)==3&&p.tier(A::Mace)==2);
    assert(submit(first,5)==R::Refused&&p.gold==555);
    assert(submit(order(),84)==R::Tempered&&p.gold==455&&levels[0]==3&&levels[2]==7);
    forged=order();forged.success=100;
    assert(submit(forged,99)==R::Refused&&p.gold==455);
    p.gold=99;assert(submit(order(),99)==R::Refused&&p.gold==99);
    assert(submit(p.offer(12,A::Shield,1),42)==R::Refused);
}
static void checkCounter(){
    Game g;g.extendedStory=true;g.selectSeries(Series::Story);
    g.phase=Reward;g.wait=6;g.purse.settle(g.boutId,1,false);g.purse.gold=1400;
    Visit v;v.begin(g,0);v.enterRoom(g);v.openCatalog(g);
    v.position={-1.78f,0,0};v.yaw=0;assert(v.atCounter());
    v.advance(g,.02f,Shove);
    for(int i=0;i<65;++i)v.advance(g,1.f/60,0);
    assert(v.shopping());
    const unsigned seed=g.rng.seed;
    auto press=[&](int code,int keys=0){v.advance(g,1.f/60,keys,0,0,0,code);};
    auto wait=[&](int keys=0){for(int i=0;i<200;++i)press(Market::NoHit,keys);};
    auto checkLoad=[&](){
        auto b=RunSave::encode(g,v,15);assert(!b.empty());
        Game r;Visit w;RunSave::Info inf;
        assert(RunSave::decode(b.data(),b.size(),r,w,inf)&&inf.room&&inf.sequence==15);
        assert(r.purse.gold==g.purse.gold&&r.purse.levels==g.purse.levels);
        assert(r.purse.models==g.purse.models&&r.purse.masks==g.purse.masks);
        assert(w.stage==v.stage&&w.sold&&r.purse.boughtBout==g.boutId);
    };
    for(int item:{A::Sword,A::Helmet,A::Shield,A::Cuirass,A::Spear}){
        press(Market::FirstTab+Market::page(item));press(A::shelf(item,0));
        const auto q=SmithQuote::forItem(g,item,0);
        assert(v.display==item&&q.possible&&!q.bill.improve&&q.bill.price>0);
        const int cash=g.purse.gold;
        press(Market::Buy);
        assert(g.purse.gold==cash-q.bill.price&&v.receipt==R::Bought);
        checkLoad();wait(Shove);
        assert(v.shopping()&&g.purse.tier(item)==1);
        press(Market::Buy,Dodge);assert(g.purse.tier(item)==1);
        press(Market::NoHit);
        const auto next=SmithQuote::forItem(g,item,0);
        assert(next.possible&&next.bill.improve&&next.bill.success==100);
        if(item==A::Helmet)assert(next.after.head>next.now.head);
        if(item==A::Shield)assert(next.after.block<next.now.block);
        if(item==A::Cuirass)assert(next.after.armor>next.now.armor);
        if(A::primary(item))assert(next.after.normal>next.now.normal);
        wait(Dodge|Shove);
        assert(v.shopping()&&g.purse.tier(item)==2&&g.purse.gold==cash-2*q.bill.price);
        const auto after=SmithQuote::forItem(g,item,0);
        assert(after.now.head==next.after.head&&after.now.normal==next.after.normal&&after.now.block==next.after.block);
        assert(after.bill.success==85);
        checkLoad();
    }
    assert(g.rng.seed==seed);
    const int before=g.purse.gold;
    press(Market::Leave);wait();
    assert(g.purse.gold==before&&v.stage==Visit::Explore&&v.canSpeak());
    press(Market::NoHit,Shove);wait();assert(v.shopping());
    checkLoad();
}
int main(){
    checkReceipts();checkCounter();
    puts("Smith: 5 purchases + 5 tempers, exact cost, retry, no stale/debounced payments, save and return OK");
}
