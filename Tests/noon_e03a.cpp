#include "../Source/BBAEBIUS/ArmoryVisit.h"
#include "../Source/BBAEBIUS/ArmorerGoods.h"
#include <cassert>
#include <cstdio>

using namespace Sand;
using Shop::Visit;
int main(){
    for(int hz:{10,30,60,120}){
        Game g;g.selectSeries(Series::Story);
        Visit v;
        const float dt=1.f/hz;
        int coins=0,takes=0;
        auto run=[&](int keys,int n){
            for(int i=0;i<n;++i){
                bool left=v.advance(g,dt,keys);
                coins+=v.cue==Visit::Coins;
                takes+=v.cue==Visit::Take;
                if(left){assert(g.leaveArmory());Shop::fitPlayer(g);break;}
            }
        };
        auto show=[&](int keys){run(keys,hz);run(0,1);assert(v.stage==Visit::Inspect);};
        auto visit=[&](){
            g.b.hp=0;for(int i=0;i<=hz;++i)g.tick(dt,0);
            assert(g.phase==Reward);
            v.begin(g,0);v.openCatalog(g);
            run(Forward,hz);show(Shove);
        };
        auto exit=[&](){
            run(0,3*hz);
            assert(v.stage==Visit::Inspect);
            run(Back,1);run(0,hz);
            assert(v.stage==Visit::Explore);
            run(Back,hz/2);run(Right,hz);run(Shove,hz);
            assert(g.phase==Fight);
        };
        visit();show(Aim);assert(v.display==Armorer::Shield);
        show(Two|Shove);assert(v.display==Armorer::Spear&&!v.sold);
        run(Shove,1);assert(v.cue==Visit::Refuse&&g.purse.gold==100);
        show(Left);run(Shove,3*hz);exit();
        assert(coins==1&&takes==1&&g.purse.gold==5&&g.a.school==School::Murmillo);
        visit();run(Shove,1);exit();
        assert(g.purse.gold==28&&g.purse.weapon==Armorer::Sword);
        visit();show(Aim);show(Two);run(Shove,1);exit();
        assert(g.purse.gold==9&&g.a.school==School::Hoplomachus);
        visit();assert(v.display==Armorer::Spear);
        show(Aim);int cash=g.purse.gold;
        run(Shove,hz);assert(g.purse.weapon==Armorer::Sword&&g.purse.gold==cash);
        assert(!v.sold&&coins==3&&takes==3);
        run(0,1);run(Shove,hz);assert(g.purse.gold==cash);
        run(0,1);run(Dodge|Shove,hz*3);
        assert(g.purse.tier(Armorer::Sword)==2&&g.purse.gold==cash-85);
        exit();assert(coins==4&&takes==3&&g.a.school==School::Murmillo); // temper, no second handover
        printf("%d Hz: shield, sword, spear, free swap, upgrade, %d payments\n",hz,coins);
    }
}
