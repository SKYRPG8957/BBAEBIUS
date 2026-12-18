#include "../Source/BBAEBIUS/ArmorerGoods.h"
#include <cassert>
#include <cstdio>

using namespace Sand;

int main(){
    Game g;
    const auto loaner=g.a.gear.weaponId,small=g.a.gear.shieldId;
    g.a.gear.weaponWear=.63f;g.a.gear.shieldWear=.71f;
    g.purse.levels[Armorer::Shield]=1;
    Shop::fitPlayer(g);
    assert(g.a.gear.owner==1&&g.a.gear.bout==g.boutId);
    assert(g.a.school==School::Murmillo&&g.a.gear.shieldId!=small&&!g.a.gear.shieldWear);
    assert(g.a.gear.weaponId==loaner&&g.a.gear.weaponWear==.63f);
    const auto tower=g.a.gear.shieldId;
    g.a.gear.shieldBroken=true;g.a.gear.shieldWear=1;
    g.a.gear.weaponBroken=true;g.a.gear.weaponWear=1;
    for(int n=0;n<120;++n)Shop::fitPlayer(g);
    assert(g.a.gear.shieldId==tower&&g.a.gear.weaponId==loaner&&!g.a.canBlock());
    assert(g.a.gear.weaponBroken&&g.a.gear.shieldBroken);
    g.purse.levels[Armorer::Spear]=1;
    assert(g.purse.equip(Armorer::Spear));
    Shop::fitPlayer(g);
    const auto spear=g.a.gear.weaponId;
    assert(g.a.school==School::Hoplomachus&&spear!=loaner&&g.a.gear.shieldId!=tower);
    assert(!g.a.gear.weaponBroken&&g.a.canBlock());
    g.purse.levels[Armorer::Mace]=1;
    assert(g.purse.equip(Armorer::Mace));
    Shop::fitPlayer(g);
    assert(g.a.weapon==1&&g.a.gear.weaponId!=spear&&g.a.school==School::Open);
    const auto mace=g.a.gear.weaponId;
    g.a.gear.weaponBroken=true;
    g.round();Shop::fitPlayer(g);
    assert(g.a.gear.weaponId!=mace&&!g.a.gear.weaponBroken&&g.a.weapon==1);
    assert(g.purse.tier(Armorer::Shield)==1&&g.purse.tier(Armorer::Spear)==1);
    std::puts("Fresh serial for changed kit only, unchanged loadout survives repeat fits, bout reset passed.");
}
