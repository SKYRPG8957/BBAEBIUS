#pragma once
#include "Duel.h"

namespace Sand::Shop {
// Two projections made with the combat functions. Do not consume gold,
// re-roll a temper, or mutate the previous hand while inspecting a weapon.
struct SmithQuote {
    struct Stats {
        float normal=1,heavy=1,armor=0,head=0,walk=1,block=1,reserve=0;
    };
    Armorer::Offer bill{};
    Stats now{},after{};
    bool possible=false;
    static Stats stats(const Game& g,const Armorer& purse,int offense,int defense){
        const auto kit=CampaignKit::worn(purse);
        const bool mace=purse.weapon==Armorer::Mace,pole=purse.weapon==Armorer::Spear;
        const float core=g.weaponMultiplier(offense);
        Stats s;
        s.normal=core*kit.load(mace,pole,false,false);
        s.heavy=core*kit.load(mace,pole,!mace,mace);
        s.armor=kit.resistance(defense,purse.tier(Armorer::Shield));
        const bool helmet=(kit.outfit(g.upgrades[2]>0?4:0)&4)!=0;
        s.head=helmet?s.armor+(1-s.armor)*kit.headProtection():0;
        s.walk=kit.pace();s.reserve=g.armorReserve(defense);
        s.block=kit.guardScale()*blockCost(kit.shield(pole?School::Hoplomachus:
            !mace&&kit.hand==2?School::Thraex:School::Open));
        return s;
    }
    static SmithQuote forItem(const Game& g,int id,int form){
        auto p=g.purse;
        SmithQuote q;
        q.bill=p.offer(g.boutId,id,form);
        q.now=q.after=stats(g,p,g.upgrades[0],g.upgrades[1]);
        if(!Armorer::item(id)||q.bill.price<0||q.bill.tier>=Armorer::MaxTier||
            (q.bill.improve&&q.bill.tier>=Armorer::limit(id)))return q;
        int next[]={g.upgrades[0],g.upgrades[1],g.upgrades[2]};
        p.gold=Armorer::MaxGold;
        const auto result=p.commission(p.offer(g.boutId,id,form),next,0);
        if(result!=Armorer::Result::Bought&&result!=Armorer::Result::Tempered)return q;
        q.after=stats(g,p,next[0],next[1]);q.possible=true;
        return q;
    }
};
}
