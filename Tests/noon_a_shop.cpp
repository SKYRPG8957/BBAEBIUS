#include "../Source/BBAEBIUS/ArmorerGoods.h"
#include "../Source/BBAEBIUS/ArmoryVisit.h"
#include <cassert>
#include <cstdio>
#define BBAEBIUS_SHOP_NATIVE
#include "../Source/BBAEBIUS/ArmoryCheck.inl"
#undef BBAEBIUS_SHOP_NATIVE
using namespace Sand;

// Previous CP03 route: buy one sword and try to leave before sleeping.
static int oldRoute(int n,float& turn){
    if(n==15)return ContinueRun|Light|One;
    if(n>=54&&n<112)return Forward;
    if(n>=117&&n<=173)return Shove;
    if(n==198)return Right;
    if(n==256)return Light;
    if(n==310)return Left;
    if(n>=375&&n<434)return Shove;
    if(n==488)return Heavy;
    const int t=n-536;
    if(t>=0&&t<30)return Back;
    if(t>=30&&t<62)turn=Tau/(4*32);
    if(t>=64&&t<123)return Forward;
    return t==148?Shove:0;
}

static void run(bool legacy){
    Game g;
    using Visit=Shop::Visit;
    Visit v;
    const float dt=1.f/60;
    g.series=Series::Story;g.field=g.playerView=true;
    g.extendedStory=!legacy;
    g.requestEntry=false;g.restart();g.climate.forced=Climate::Clear;
    int n=0,fights=0,leaves=0,orders=0,refusals=0;
    auto inside=[&](){return g.phase==Reward&&g.wait>.85f;};
    for(int frame=46;frame<1981;frame++){
        float turn=0;
        int keys=0;
        g.think=5;
        if(g.phase==Fight){
            n=0;
            if(++fights==32&&g.level<3)g.b.hp=0;
        }else{
            fights=0;
            if(inside()){
                ++n;
                keys=legacy?oldRoute(n,turn):ShopVisitKeys(n,g.level,turn);
            }
        }
        const bool inReward=g.phase==Reward;
        const bool leaving=inReward&&v.advance(g,dt,keys,turn);
        g.tick(dt,inReward?0:keys);
        if(inside()&&v.bout!=g.boutId)v.begin(g,keys);
        // In CP03 ArmoryCaption activates the catalog and lodging each frame.
        if(inside()){v.openCatalog(g);v.enterRoom(g);}
        if(leaving){
            assert(g.leaveArmory()&&v.departed);
            Shop::fitPlayer(g);
            ++leaves;
            if(legacy){
                assert(g.level==2&&g.purse.gold==15&&!v.rested&&leaves==1&&g.upgrades[0]==1);
                return;
            }
            if(leaves==1)assert(frame==1264&&n==1136&&g.level==2&&g.purse.gold==15&&
                g.upgrades[0]==1&&g.a.power>1.18f&&!g.a.weapon&&v.rested);
            else assert(g.level==3&&g.purse.gold==123&&!v.rested);
        }
        if(legacy){
            if(n==674)assert(v.atDoor()&&v.canRest());
            if(n==684)assert(v.cue==Visit::Latch&&v.stage==Visit::Depart);
            continue;
        }
        assert(!ShopExpired(frame,g.level,n,inside()));
        if(g.phase==Fight&&g.level==3&&fights==26){
            assert(leaves==2&&orders==1&&refusals==1);
            assert(g.upgrades[0]==1&&g.upgrades[1]==0&&g.purse.tier(Armorer::Sword)==1);
            std::printf("CP03 shop end frame=%d leaves=%d orders=%d refusals=%d gold=%d\n",
                frame,leaves,orders,refusals,g.purse.gold);
            return;
        }
        if(!inside())continue;
        orders+=v.cue==Visit::Coins;
        refusals+=v.cue==Visit::Refuse;
        if(n==49)assert(!v.seen&&v.lodging&&v.catalog);
        if(n==183)assert(v.stage==Visit::Inspect&&v.display==0&&!v.sold);
        if(n==248)assert(v.display==(g.level==1?1:2));
        if(g.level==2){
            if(n==268)assert(v.shopping()&&v.display==Armorer::Helmet&&g.purse.gold==123);
            if(n==333)assert(v.stage==Visit::Explore&&!v.sold&&!v.canRest()&&g.purse.gold==123);
            if(n==487)assert(v.atDoor()&&!v.sold&&!v.rested&&!v.canRest());
            continue;
        }
        if(n==284)assert(v.denial>0&&g.purse.price(Armorer::Mace)-g.purse.gold==45);
        if(n==354||n==409||n==466||n==650){
            const int expected=n==354?Armorer::Cuirass:n==409?Armorer::Shield:n==466?Armorer::Spear:Armorer::Sword;
            assert(v.display==expected&&v.stage==Visit::Inspect&&g.purse.gold==100&&!v.sold);
        }
        if(n==529)assert(v.stage==Visit::Explore&&!v.sold);
        if(n==722)assert(v.stage==Visit::Handover&&v.push>.97f&&v.sold&&g.purse.gold==15);
        if(n==823)assert(v.stage==Visit::Explore&&v.canRest());
        if(n==915)assert(v.atBed()&&v.stage==Visit::Recline&&v.resting()&&v.canRest());
        if(n==966)assert(v.stage==Visit::Wake&&v.resting());
        if(n==1065)assert(v.stage==Visit::Explore&&v.rested&&!v.canRest());
        if(n==1110)assert(v.atDoor()&&v.rested&&!v.canRest()&&g.purse.gold==15);
    }
    assert(false&&"shop watchdog");
}
int main(){
    assert(ShopExpired(1981,1,0,false)&&ShopExpired(1299,1,1171,true));
    assert(ShopExpired(1840,2,551,true)&&!ShopExpired(1264,2,1136,false));
    run(true);run(false);
}
