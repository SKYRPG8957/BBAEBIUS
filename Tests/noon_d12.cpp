#include "../Source/BBAEBIUS/Duel.h"
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <iterator>

using namespace Sand;

namespace {
#define CHECK(expr) do { if (!(expr)) { \
    std::fprintf(stderr,"D12 line %d: %s\n",__LINE__,#expr); std::abort(); \
} } while (false)

void clean(const Fighter& f, unsigned bout, int weapon) {
    CHECK(f.hp==f.maxHp && f.hp>0 && f.weapon==weapon);
    CHECK(!f.held && !f.swing && !f.charging && !f.block && !f.parry);
    CHECK(!f.swingSerial && f.throwing==Throw::None && !f.finisher);
    CHECK(!f.severed && !f.ankle && !f.legLost && !f.bothLegsLost && !f.headLost);
    CHECK(!f.shieldDelay && !f.armPain && !f.rightArmInjury && !f.bleed && !f.bleedRight && !f.drip);
    CHECK(!f.wounds.deep && !f.wounds.shallow && !f.wounds.recordedBleed && f.warmth==100);
    CHECK(f.trauma.ending==Condition::Active && !f.trauma.grip && !f.trauma.sequence);
    CHECK(f.headClock.bout==bout && !f.headClock.lastContact && !f.bluntContact);
    CHECK(f.headClock.phase==HeadImpactClock::Phase::Clear && !f.headClock.remaining);
    for (float damage:f.injury) CHECK(!damage);
    CHECK(f.touchSerial==0 && f.lastSide==-1 && f.hitAge==10);
    for (const auto& hit:f.touches)
        CHECK(!hit.serial && !hit.depth && !hit.load && !hit.guarded && !hit.detached && !hit.measured.valid());
}

void checkRound(Game& g, bool team, bool mace) {
    CHECK(g.phase==Fight && g.card.teams()==team);
    CHECK(!g.focusChanges && !g.handOver && !g.missile.flying());
    CHECK(!g.hurtHero && !g.hurtRival && !g.lastContact.depth && !g.lastContact.drops);
    for (unsigned id=1;id<=5;++id)
        CHECK(!g.impactPoint(true,id).strength && !g.impactPoint(false,id).strength);
    for (const auto& d:g.dust) CHECK(!d.life && !d.dripOwner && !d.hitOwner);
    for (const auto& item:g.debris) CHECK(!item.active);
    for (const auto& shield:g.squadShields) CHECK(!shield.active && !shield.spin);
    CHECK(g.purse.mace==mace && g.purse.weapon==(mace?Armorer::Mace:-1));
    CHECK(g.purse.tier(Armorer::Mace)==int(mace) && g.upgrades[0]==int(mace));
    clean(g.a,g.boutId,int(mace));
    clean(g.b,g.boutId,0);
    CHECK(g.b.slot==0 && g.bySlot(0)==&g.b && &g.shieldFor(g.a)==&g.debris[3]);
    CHECK(&g.shieldFor(g.b)==(team?&g.squadShields[0]:&g.debris[7]));
    CHECK(g.standing(true)==(team?5:1) && g.standing(false)==(team?5:1));
    for (int i=0;i<4;++i) {
        auto& pair=g.lanes[i];
        CHECK(!pair.challengesRider);
        clean(pair.ally,team?g.boutId:0,0);
        clean(pair.rival,team?g.boutId:0,0);
        if (team) {
            CHECK(pair.ally.slot==i+5 && pair.rival.slot==i+1);
            CHECK(g.bySlot(i+5)==&pair.ally && g.bySlot(i+1)==&pair.rival);
            CHECK(pair.ally.school==TeamAllies[i] && pair.rival.school==TeamRivals[i]);
            CHECK(pair.ally.rank==2 && pair.rival.rank==3);
            CHECK(pair.allyThink>0 && pair.allyThink<1 && pair.rivalThink>0 && pair.rivalThink<1);
        } else {
            CHECK(!g.bySlot(i+5) && !g.bySlot(i+1));
            CHECK(pair.ally.school==School::Open && pair.rival.school==School::Open);
            CHECK(!pair.ally.slot && !pair.rival.slot && !pair.allyThink && !pair.rivalThink);
        }
    }
}

// Fill the whole four-touch ring, including a measured point. Tag the last
// hit by slot so a focus swap cannot pass by exchanging identical actors.
void wound(Game& g, Fighter& f, int tag, float dt) {
    for (unsigned i=1;i<Fighter::TouchCount;++i) CHECK(f.receive(Swing,Head,.1f,0,false)>0);
    const bool right=tag%2!=0;
    const float depth=f.receive(Slash,Arm,1,1,false,int(right));
    CHECK(depth>.7f && f.hp>0 && f.bleed>0 && f.touchSerial==Fighter::TouchCount);
    CHECK(f.bleedRight==right && f.bluntContact==Fighter::TouchCount-1);
    for (unsigned i=1;i<=Fighter::TouchCount;++i) CHECK(f.touch(i).serial==i);
    auto& measured=f.touches[f.touchSerial%Fighter::TouchCount].measured;
    measured.time=.5f; measured.bone=tag; measured.zone=Arm; measured.right=right;
    g.impact=depth;
    g.contact(f);
    g.lastContact=impactLook(Slash,Arm,depth,false,depth);
    const auto before=g.count;
    g.dripFrom(f,dt);
    CHECK(g.count==before+1 && f.drip>0);
    const auto& drop=g.dust[before%std::size(g.dust)];
    CHECK(drop.life>0 && drop.dripOwner==(&f==&g.a?1:2+tag) && drop.hitZone==Arm && drop.rightSide==right);
    if (usesShield(f.school)) g.shieldFor(f).drop(f,3,{1,0,0});
    if (&f!=&g.a) f.weapon=tag%2;
}

void dirtyTeam(Game& g, float dt) {
    checkRound(g,true,true);
    wound(g,g.a,9,dt);
    wound(g,g.b,0,dt);
    for (auto& pair:g.lanes) {
        wound(g,pair.ally,pair.ally.slot,dt);
        wound(g,pair.rival,pair.rival.slot,dt);
    }
    CHECK(g.hurtHero==5 && g.hurtRival==5 && g.lastContact.drops>0);
    for (unsigned id=1;id<=5;++id)
        CHECK(g.impactPoint(true,id).strength>0 && g.impactPoint(false,id).strength>0);
    CHECK(g.shieldFor(g.a).active && g.a.weapon==1 && g.a.touch(g.a.touchSerial).measured.bone==9);
    for (auto& pair:g.lanes) {
        const int old=g.b.slot, next=pair.rival.slot;
        g.swapFocus(pair);
        CHECK(g.b.slot==next && pair.rival.slot==old);
        pair.allyThink=pair.rivalThink=7;
        pair.challengesRider=true;
    }
    CHECK(g.focusChanges==4);
    for (int slot=0;slot<9;++slot) {
        const Fighter* f=g.bySlot(slot);
        CHECK(f && f->slot==slot && f->weapon==slot%2 && f->hp<f->maxHp && f->bleed>0);
        CHECK(&g.shieldFor(*f)==&g.squadShields[slot]);
        CHECK(g.shieldFor(*f).active==usesShield(f->school));
        const auto& hit=f->touch(f->touchSerial);
        CHECK(hit.serial==Fighter::TouchCount && hit.right==(slot%2!=0) && hit.measured.valid());
        CHECK(hit.measured.bone==slot && hit.measured.right==hit.right && f->drip>0);
    }
}

void win(Game& g, int hz) {
    // Use the game's settlement and armory transitions. Only the result of
    // the fight is forced, as in noon_a_run.cpp.
    const float dt=1.f/hz;
    if (g.card.teams())
        for (auto& pair:g.lanes) pair.rival.finish(Condition::Incapacitated);
    g.b.finish(Condition::Incapacitated);
    g.tick(dt,0);
    CHECK(g.phase==(g.level==NoonLength?Champion:Reward));
    const int paid=g.purse.gold;
    for (int i=0;i<hz;++i) g.tick(dt,0);
    CHECK(g.wait>.85f && g.purse.gold==paid && g.purse.paidBout==g.boutId);
    if (g.level==2) CHECK(g.purse.order(g.boutId,Armorer::Mace,1,g.upgrades));
}

void run(int hz) {
    const float dt=1.f/hz;
    Game g;
    g.field=true;
    g.extendedStory=true;
    g.selectSeries(Series::Story);
    for (int i=1;i<7;++i) {
        win(g,hz);
        CHECK(g.leaveArmory() && g.level==i+1);
    }
    const unsigned teamBout=g.boutId;
    const int gold=g.purse.gold;
    dirtyTeam(g,dt);
    g.round(); // Same encounter, new bout. Equipment stays with the player.
    CHECK(g.boutId==teamBout+1 && g.purse.gold==gold);
    dirtyTeam(g,dt);
    Game retry=g;
    retry.a.finish(Condition::Incapacitated);
    retry.tick(dt,0);
    CHECK(retry.phase==Defeat);
    for (int i=0;i<hz;++i) retry.tick(dt,0);
    retry.tick(dt,Restart);
    CHECK(retry.level==1 && !retry.endless && !retry.purse.gold && retry.boutId==g.boutId+1);
    checkRound(retry,false,false);

    // Classic returns early in prepareCard. Neither route can retain a lane.
    for (Series mode:{Series::Infinite,Series::Classic}) {
        Game menu=g;
        menu.selectSeries(mode);
        CHECK(menu.level==1 && menu.endless==(mode==Series::Infinite));
        CHECK(!menu.purse.gold && menu.boutId==g.boutId+1);
        checkRound(menu,false,false);
    }

    // Finish the 5v5, leave through the bridge and take the actual 18 -> 19 route.
    for (int i=7;i<=NoonLength;++i) {
        if (i==NoonLength) wound(g,g.b,0,dt);
        win(g,hz);
        const unsigned prior=g.boutId;
        if (i==NoonLength) {
            const int paid=g.purse.gold;
            g.tick(dt,ContinueRun);
            CHECK(g.phase==Reward && g.endless && g.series==Series::Infinite);
            CHECK(g.purse.gold==paid && g.boutId==prior && g.b.touchSerial);
        }
        CHECK(g.leaveArmory() && g.level==i+1 && g.boutId==prior+1);
        CHECK(g.card.bridge()==(i==7));
        checkRound(g,false,true);
    }
    CHECK(g.level==19 && g.endless && g.card.mounted());
    CHECK(g.b.receive(Slash,Arm,1,1,false,1)>0 && g.b.touchSerial==1);
    CHECK(g.b.touch(1).right && !g.b.touch(1).measured.valid());
    std::printf("D12 %d Hz: two 10-slot passes, 8 swaps, defeat restart, direct infinite, bridge and 18 -> 19 OK\n",hz);
}
} // namespace

int main() {
    for (int hz:{30,60,120}) run(hz);
}
