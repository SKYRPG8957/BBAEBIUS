#pragma once
#include "Duel.h"

namespace Sand::Shop {
// Apply once at round setup, before spawning the two weapon meshes.
// Keep the main-hand grip separate from the purchased shield geometry.
inline void fitPlayer(Game& g){
    const Armorer& p=g.purse;
    const int guard=p.tier(Armorer::Shield);
    const bool spear=p.weapon==Armorer::Spear&&p.tier(Armorer::Spear);
    g.a.weapon=p.mace?1:0;
    g.a.fittings=CampaignKit::worn(p);
    if(g.extendedStory)g.a.bareHead=(g.a.fittings.outfit(g.upgrades[2]>0?4:0)&4)==0;
    g.a.school=spear?School::Hoplomachus:
        !p.mace&&g.a.fittings.hand==2?School::Thraex:
        g.a.fittings.board==1&&!p.mace?School::Murmillo:School::Open;
    // The final shop selection can change after round() issues the loaner.
    g.equipGear(g.a,1);
    g.a.armor=cap(cap(.10f*g.upgrades[1],0,.58f)+cap(.04f*guard,0,.16f)+g.a.fittings.protection(),0,.79f);
}
} // namespace Sand::Shop
