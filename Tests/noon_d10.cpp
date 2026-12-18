#include "../Source/BBAEBIUS/ActionGate.h"
#include "../Source/BBAEBIUS/BleedTrace.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
namespace {
using Gate = ActionGate;
using Hands = Gate::Hands;
constexpr Hands full{10,21,0}, trident{11,0,31}, bare{0,0,0};

struct Pairing {
    Game g;
    Fighter& f;
    Fighter& t;
    float dt;
    Pairing(int hz,bool hero) : f(hero ? g.a : g.b), t(hero ? g.b : g.a), dt(1.f/hz) {
        f.p = {}; t.p = {1,0,0}; f.face = {1,0,0}; t.face = {-1,0,0};
        f.hp = f.maxHp = t.hp = t.maxHp = 500;
        f.armor = t.armor = 0;
    }
    void prime(Fighter& who,int move) {
        who.start(move,.5f,&who != &g.a);
        who.swing = .38f + dt*.5f;
    }
};

struct Stats { int guard = 0, bash = 0, weapon = 0, charge = 0, net = 0; };

// Force the #49 case of a dropped shield and an intact left hand. CP03
// normally couples these two losses. Count the unmodified path separately.
void lostShield(int hz,bool hero,Stats& old) {
    for (bool check : {false,true}) {
        Pairing scene(hz,hero);
        auto& g = scene.g; auto& f = scene.f; auto& t = scene.t;
        f.block = true;
        assert(f.receive(Slash,Chest,1,.5f) == 0 && f.hp == 500);
        g.shieldFor(f).drop(f,3,{});
        f.parry = .12f;
        assert(!f.severed && !g.fallGuard(f));
        const auto now = Gate::legacy(g,f,full);
        if (check) {
            Gate::refresh(g,f,full,now);
            assert(!f.block && !f.parry && !Gate::guard(g,f,now));
            assert(!Gate::ready(g,f,now,Bash) && Gate::ready(g,f,now,Slash));
        }
        scene.prime(t,Slash);
        g.strike(t,f,scene.dt);
        if (!check) old.guard += f.hp == 500;
        else {
            assert(f.hp < 500 && !g.blocks && !g.deflections && (g.hurtHero+g.hurtRival) == 1);
            g.strike(t,f,scene.dt);
            assert((g.hurtHero+g.hurtRival) == 1);
            for (int frame=0;frame<2*hz;++frame) f.decay(scene.dt);
            assert(!Gate::guard(g,f,Gate::legacy(g,f,full)));
            assert(Gate::guard(g,f,{10,22,0})); // a new attached ID, not the old relic
        }
    }
    for (bool check : {false,true}) {
        Pairing scene(hz,hero);
        auto& g = scene.g; auto& f = scene.f; auto& t = scene.t;
        scene.prime(f,Bash);
        auto start = Gate::bind(g,f,full,17);
        assert(Gate::permits(g,f,full,17,start));
        g.shieldFor(f).drop(f,3,{});
        auto now = Gate::legacy(g,f,full);
        assert(!Gate::permits(g,f,now,17,start));
        if (check) Gate::refresh(g,f,full,now);
        g.strike(f,t,scene.dt);
        if (!check) old.bash += t.hp < 500;
        else assert(!f.swing && t.hp == 500 && !g.swishes && !g.contacts);
    }
}

void weaponHand(int hz,bool hero,Stats& old) {
    for (bool check : {false,true}) {
        Pairing scene(hz,hero);
        auto& g = scene.g; auto& f = scene.f; auto& t = scene.t;
        scene.prime(f,Slash);
        auto start = Gate::bind(g,f,full,2);
        const auto depth = f.receive(Slash,Arm,1,1,false,1);
        assert(depth == 1 && f.rightArmInjury == 1 && !f.severed);
        if (check) Gate::refresh(g,f,full,full,true);
        g.strike(f,t,scene.dt);
        if (!check) old.weapon += t.hp < 500;
        else {
            assert(!Gate::permits(g,f,full,2,start) && !f.swing && t.hp == 500);
            assert(Gate::guard(g,f,full) && !Gate::ready(g,f,full,Slash));
            for (int i=0;i<2*hz;++i) f.decay(scene.dt);
            assert(Gate::ready(g,f,full,Slash));
        }
    }
    Pairing scene(hz,hero);
    auto& g = scene.g; auto& f = scene.f;
    // Charge input does not overwrite the last move until start().
    f.move = Bash; f.held = Light; f.charging = .43f;
    g.pendingAttack = Heavy; g.bufferTime = .12f;
    f.receive(Slash,Arm,1,1,false,1);
    old.charge += bool(f.held);
    const float hp = f.hp, charge = f.cool, breath = f.breath;
    const unsigned seed = g.rng.seed;
    Gate::refresh(g,f,full,full,true);
    Gate::refresh(g,f,full,full,true);
    assert(!f.held && !f.charging && Gate::guard(g,f,full));
    assert(g.pendingAttack == (hero ? 0 : Heavy) && g.bufferTime == (hero ? 0.f : .12f));
    assert(f.hp == hp && f.cool == charge && f.breath == breath && seed == g.rng.seed);

    for (int move : {Slash,Bash}) {
        Pairing other(hz,hero);
        other.prime(other.f,move);
        auto mark = Gate::bind(other.g,other.f,full,1);
        other.f.receive(Slash,Arm,1,move == Bash ? 1.f : 0.f,false,1);
        Gate::refresh(other.g,other.f,full,full,move == Bash);
        assert(Gate::permits(other.g,other.f,full,1,mark));
        other.g.strike(other.f,other.t,other.dt);
        assert(other.t.hp < 500); // intact shield bash or weak graze on weapon arm
    }
}

void injuredArm(int hz,bool hero) {
    Pairing scene(hz,hero);
    auto& g = scene.g; auto& f = scene.f;
    BleedTrace trace;
    trace.reset(g.boutId);
    Contact c;
    c.time = .5f; c.point = {.01f,.03f,.08f}; c.zone = Arm; c.bone = 12;
    c.normal = {1,0,0}; c.relative = {-7,0,0};
    scene.prime(f,Slash);
    auto ticket = Gate::bind(g,f,full,1);
    Fighter before = f;
    const float depth = f.receive(Slash,Arm,1,.4f,false,0);
    assert(trace.record(g,g.boutId,1,before,f,c,Slash,depth,1,0).valid());
    Gate::refresh(g,f,full,full);
    assert(f.shieldDelay > 0 && !f.severed && !Gate::available(g,f,full).guard);
    assert(Gate::permits(g,f,full,1,ticket)); // the other hand is still swinging
    g.strike(f,scene.t,scene.dt);
    assert(scene.t.hp < 500);
    const float hp = f.hp;
    for (int i=0;i<hz;++i) {
        f.decay(scene.dt);
        g.strike(f,scene.t,scene.dt);
    }
    assert(f.hp < hp && f.warmth < 100 && Gate::guard(g,f,full));
    f.block = true; f.parry = .1f;
    before = f;
    const float blocked = f.receive(Slash,Arm,1,1);
    assert(blocked == 0 && f.hp == before.hp && f.bleed == before.bleed);
    assert(!trace.record(g,g.boutId,2,before,f,c,Slash,blocked,1,0).valid());
    assert(trace.origin(g,f,Arm,true).bone == c.bone && !trace.origin(g,f,Arm,true).right);
    before = f;
    const float follow = f.receive(Slash,Arm,1,1,false,0);
    assert(trace.record(g,g.boutId,3,before,f,c,Slash,follow,1,0).reopened);
    g.detach(f,Up);
    assert(f.severed && g.shieldFor(f).active);
    for (int i=0;i<2*hz;++i) {
        f.decay(scene.dt);
        Gate::refresh(g,f,full,full);
        assert(!Gate::guard(g,f,full) && !Gate::ready(g,f,full,Bash));
        assert(!Gate::available(g,f,full).net && !trace.origin(g,f,Arm,false).valid());
    }
    assert(Gate::ready(g,f,full,Slash));
    f.school = School::Retiarius;
    assert(!Gate::available(g,f,trident).net);
    f.school = School::Open;
    assert(!Gate::guard(g,f,{10,22,0}));
}

void throwing(int hz,bool hero,Stats& old) {
    for (bool hit : {false,true}) {
        Pairing scene(hz,hero);
        auto& g = scene.g; auto& f = scene.f;
        f.school = School::Retiarius;
        assert(!Gate::ready(g,f,bare,Net) && Gate::ready(g,f,trident,Net));
        scene.prime(f,Net);
        f.throwing = Throw::CastNet;
        const auto start = Gate::bind(g,f,trident,1);
        if (hit) {
            f.receive(Slash,Arm,1,1,false,0);
            assert(f.shieldDelay > 0 && !f.severed);
            old.net += bodyAllows(f,Net);
        }
        Gate::refresh(g,f,trident,trident);
        assert(Gate::permits(g,f,trident,1,start) == !hit);
        assert((f.throwing == Throw::CastNet) == !hit);
        // The CP03 automatic throw path belongs to the primary opponent.
        if (!hero) {
            g.strike(f,scene.t,scene.dt);
            assert(g.missile.flying() == !hit);
        }
        if (hit) {
            for (int i=0;i<2*hz;++i) f.decay(scene.dt);
            assert(Gate::ready(g,f,trident,Net) && !Gate::permits(g,f,trident,1,start));
        }
    }
    Pairing scene(hz,hero);
    auto& g = scene.g; auto& f = scene.f;
    f.school = School::Slinger;
    scene.prime(f,Swing);
    f.throwing = Throw::Stone;
    auto throwStart = Gate::bind(g,f,full,3);
    assert(Gate::permits(g,f,full,3,throwStart));
    Gate::refresh(g,f,full,bare);
    assert(!f.swing && f.throwing == Throw::None && !Gate::permits(g,f,full,3,throwStart));
}

void replacement(int hz,bool hero) {
    for (int move : {Slash,Thrust,Swing,Smash,Trip,Bash}) {
        Pairing scene(hz,hero);
        auto& g = scene.g; auto& f = scene.f;
        assert(Gate::ready(g,f,full,move));
        scene.prime(f,move);
        const auto start = Gate::bind(g,f,full,3);
        assert(!Gate::ready(g,f,full,move) && Gate::permits(g,f,full,3,start));
        assert(!Gate::permits(g,f,full,4,start));
        const Hands other = move == Bash ? Hands{0,21,0} : Hands{10,0,0};
        Gate::refresh(g,f,full,other);
        assert(Gate::permits(g,f,other,3,start));
        const Hands swapped{12,22,0};
        assert(!Gate::permits(g,f,swapped,3,start));
        Gate::refresh(g,f,other,swapped);
        g.strike(f,scene.t,scene.dt);
        assert(!f.swing && scene.t.hp == 500 && !g.contacts);
        for (int i=0;i<2*hz;++i) f.decay(scene.dt);
        assert(Gate::ready(g,f,swapped,move));
        scene.prime(f,move);
        assert(!Gate::permits(g,f,swapped,3,start));
        g.round();
        scene.prime(f,move);
        assert(!Gate::permits(g,f,full,3,start));
    }
}

void collapse(int hz,bool hero) {
    for (int mode=0;mode<6;++mode) {
        Pairing scene(hz,hero);
        auto& g = scene.g; auto& f = scene.f;
        BoutResult result;
        result.reset(g.boutId);
        const int gold = g.purse.gold;
        scene.prime(f,Trip);
        const auto trip = Gate::bind(g,f,full,1);
        assert(Gate::permits(g,f,full,1,trip));
        f.skill = .2f;
        switch (mode) {
        case 0:
            for (int i=0;i<4;++i) {
                f.receive(Slash,Leg,1,1,false,i/2);
                Gate::refresh(g,f,full,full);
                if (i == 1) {
                    const auto use = Gate::available(g,f,full);
                    assert(f.legLost && f.hop && !use.step[0] && use.step[1]);
                    assert(!f.swing && !use.allows(Trip) && use.allows(Slash));
                }
            }
            assert(f.bothLegsLost && !f.hop);
            break;
        case 1:
            for (int i=0;i<3;++i) f.receive(Slash,Head,1,1,false);
            assert(f.headLost && f.trauma.ending == Condition::Immediate);
            break;
        case 2:
            f.receive(Thrust,Chest,1,1,false);
            assert(f.lung > 0 && f.breath > 0);
            break;
        case 3:
            f.receive(Smash,Head,1,1,false);
            assert(f.headClock.pending() && f.hp > 0);
            break;
        case 4:
            f.receive(Slash,Chest,1,.42f,false);
            assert(f.bleed > 0);
            f.hp = .001f;
            break;
        case 5:
            f.loseFoot(hero);
            assert(f.ankle && f.rightFoot == hero && !Gate::available(g,f,full).allows(Trip));
            break;
        }
        for (int i=0;f.hp > 0 && i<15*hz;++i) f.decay(scene.dt);
        assert(f.hp == 0);
        if (mode == 2) assert(!f.breath);
        if (mode == 4) assert(f.trauma.ending == Condition::Delayed);
        Gate::refresh(g,f,full,full);
        assert(!Gate::guard(g,f,full) && !Gate::permits(g,f,full,1,trip));
        for (int move=Slash;move<=Net;++move) assert(!Gate::ready(g,f,full,move));
        g.strike(f,scene.t,scene.dt);
        assert(scene.t.hp == 500);
        g.tick(scene.dt,0);
        assert(g.phase == (hero ? Defeat : Reward) && result.take(g).started());
        const int paid = g.purse.gold;
        assert(hero ? paid == gold : paid > gold && g.purse.paidBout == g.boutId);
        for (int i=0;i<2*hz;++i) {
            g.tick(scene.dt,Light|Guard|Shove);
            assert(!g.a.swing && !g.b.swing && !g.a.block && !g.b.block);
            assert(!result.take(g).started() && paid == g.purse.gold && !g.contacts);
        }
    }
}

void keyboard(int hz) {
    const float dt = 1.f/hz;
    for (bool check : {false,true}) {
        Game g;
        g.think = 10;
        g.tick(dt,Shove);
        assert(g.a.move == Bash && g.a.swing);
        for (int i=0;i<2*hz && g.a.cool;++i) g.tick(dt,0);
        assert(!g.a.cool && !g.a.swing);
        g.tick(dt,Light);
        assert(g.a.move == Bash && g.a.held == Light && g.a.charging > 0);
        g.a.receive(Slash,Arm,1,1,false,1);
        if (check) Gate::refresh(g,g.a,full,full,true);
        bool fired = false;
        for (int i=0;i<2*hz;++i) {
            g.tick(dt,0);
            fired |= (g.swishes & 1) != 0;
        }
        if (check) assert(!fired && !g.a.swing && !g.a.held);
        else std::printf("D10 %d Hz: unassisted Shove -> Light -> right hit -> release fired %d\n",
                         hz,int(fired));
    }
    Game g;
    g.a.guard = 1;
    g.a.block = true;
    assert(g.a.receive(Smash,Chest,1,1) == 0 && g.a.broken > 0);
    assert(!Gate::guard(g,g.a,full));
    for (int i=0;i<2*hz;++i) g.a.decay(dt);
    assert(Gate::guard(g,g.a,full) && !Gate::guard(g,g.a,{10,0,0}));
}

void slots() {
    Game g;
    g.series = Series::Story; g.level = 7; g.round();
    assert(g.card.teams());
    bool seen[10]{};
    auto visit = [&](Fighter& f) {
        const int id = Gate::owner(g,f);
        assert(id >= 0 && id < 10 && !seen[id]);
        seen[id] = true;
        f.school = School::Open;
        if (id%2) g.shieldFor(f).drop(f,3,{});
        assert(Gate::guard(g,f,Gate::legacy(g,f,full)) == !(id%2));
    };
    visit(g.a); visit(g.b);
    for (auto& lane : g.lanes) { visit(lane.ally); visit(lane.rival); }
    const int old = Gate::owner(g,g.b);
    g.b.start(Slash,1,true);
    const auto ticket = Gate::bind(g,g.b,full,3);
    g.swapFocus(g.lanes[0]);
    assert(Gate::owner(g,g.lanes[0].rival) == old);
    assert(!Gate::guard(g,g.lanes[0].rival,Gate::legacy(g,g.lanes[0].rival,full)));
    assert(Gate::guard(g,g.b,Gate::legacy(g,g.b,full)));
    g.b.start(Slash,1,true);
    assert(!Gate::permits(g,g.b,full,3,ticket));
    Fighter copy = g.b;
    assert(Gate::owner(g,copy) < 0 && !Gate::bind(g,copy,full,3).item);
    g.round();
    assert(Gate::legacy(g,g.b,full).shield == full.shield);
}
} // namespace

int main() {
    slots();
    for (int hz : {30,60,120}) {
        keyboard(hz);
        Stats old;
        for (bool hero : {false,true}) {
            lostShield(hz,hero,old);
            weaponHand(hz,hero,old);
            injuredArm(hz,hero);
            throwing(hz,hero,old);
            replacement(hz,hero);
            collapse(hz,hero);
        }
        std::printf("D10 %d Hz: ungated shield/bash/weapon/charge/net %d/%d/%d/%d/%d, gated 0; "
                    "two roles, 12 exits, no duplicate result or payment\n",
                    hz,old.guard,old.bash,old.weapon,old.charge,old.net);
    }
}
