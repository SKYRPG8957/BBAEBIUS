#include "../Source/BBAEBIUS/LandingPose.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

using namespace Sand;

static void inactive(const Fighter& f) {
    const auto b = BodyReaction::derive(f, 3, .36f);
    assert(!b.active && !b.breathing && !b.oneLeg && !b.braceLeft && !b.braceRight);
    assert(!b.support.active && !b.support.grounded && !b.support.hopping);
    for (auto limb : b.support.usable) assert(!limb.palm && !limb.knee && !limb.sole);
    const auto use = BodyUse::from(f);
    assert(!use.step[0] && !use.step[1] && !use.guard);
    for (int move = Slash; move <= Net; ++move) assert(!bodyAllows(f, move));
}

static void balance(int hz, bool hero) {
    Game g;
    Fighter& f = hero ? g.a : g.b;
    f.hp = f.maxHp = 500;
    f.skill = .85f;
    const float dt = 1.f / hz;
    LandingMotion motion;
    FallEdges edges;
    edges.reset(g.boutId);
    const auto full = BodyUse::from(f);
    assert(full.guard && full.allows(Bash) && full.allows(Trip) && full.allows(Slash));
    // CP01 also exercises all seven actions on an Open-school test pair.
    // The contact check must only require the net hand, not select a class.
    assert(full.allows(Net));
    for (int i = 0; i < 2; ++i) f.receive(Slash, Leg, 1, 1, false);
    int hops = 0;
    float peak = 0;
    for (int i = 0; i < hz * 3; ++i) {
        const auto body = BodyReaction::derive(f, i * dt, 0);
        const auto use = BodyUse::from(f);
        const auto event = edges.take(g.boutId, f, true, true);
        assert(!event.start && !event.dropLeft && !event.dropWeapon);
        assert(!use.step[0] && !use.allows(Trip) && !body.buckle[0]);
        const auto pose = motion.sample(body, 0);
        assert(!pose.load.side[0].sole && !pose.load.side[0].knee);
        if (f.hop > 0) {
            ++hops;
            assert(body.oneLeg && use.step[1] && pose.load.side[1].sole == 1);
            assert(body.buckle[1] == .77f - .53f * body.hop);
            peak = fmaxf(peak, body.buckle[1]);
        } else {
            assert(!body.oneLeg && !use.step[1] && body.low);
        }
        f.decay(dt);
    }
    assert(std::fabs(hops * dt - 2.25f) <= dt + .0001f && peak > .76f);
    assert(f.prone() && !f.hop);
    for (int i = 0; i < 2; ++i) f.receive(Slash, Leg, 1, 1, false, 1);
    assert(f.bothLegsLost && f.trauma.falling());
    for (int i = 0; i < 3 * hz; ++i) {
        const auto body = BodyReaction::derive(f, i * dt, 0);
        const auto use = BodyUse::from(f);
        assert(body.low && !body.oneLeg && !body.buckle[0] && !body.buckle[1]);
        assert(!use.step[0] && !use.step[1] && !use.allows(Trip));
        const auto pose = motion.sample(body, 0);
        for (auto side : pose.load.side) assert(!side.sole && !side.knee);
        f.decay(dt);
    }
    assert(f.crawling() && BodyUse::from(f).allows(Thrust));
    f.finish(Condition::Incapacitated);
    const auto end = edges.take(g.boutId, f, true, true);
    assert(end.start && end.dropWeapon && !end.back[0] && !end.back[1]);
    inactive(f);

    for (int side : {0, 1}) {
        g.round();
        f.loseFoot(side == 1);
        float bend = 0;
        for (int i = 0; i < hz; ++i) {
            f.decay(dt);
            const auto b = BodyReaction::derive(f, i * dt, 0);
            assert(!b.support.usable[side].sole && !BodyUse::from(f).step[side]);
            assert(!b.oneLeg && b.support.usable[side].knee);
            bend = fmaxf(bend, b.buckle[side]);
            if (!f.trauma.descending()) assert(!b.buckle[side]);
        }
        assert(bend > .4f);
    }
}

static void equipment(int hz, bool hero) {
    Game g;
    Fighter& f = hero ? g.a : g.b;
    f.hp = f.maxHp = 500;
    FallEdges edges;
    edges.reset(g.boutId);
    f.start(Bash, 0, !hero);
    f.receive(Slash, Arm, 1, 1, false, 1);
    assert(!f.severed && BodyUse::from(f).guard);
    f.receive(Slash, Arm, 1, 1, false);
    assert(!f.severed && !BodyUse::from(f).guard);
    assert(!edges.take(g.boutId, f, true, true).dropLeft);
    f.receive(Slash, Arm, 1, 1, false);
    assert(f.severed && !f.swing);
    assert(!edges.take(g.boutId + 1, f, true, true).dropLeft);
    auto loss = edges.take(g.boutId, f, true, true);
    assert(loss.dropLeft && !loss.start && !loss.dropWeapon);
    assert(!BodyUse::from(f).allows(Bash) && BodyUse::from(f).allows(Slash));
    f.school = School::Retiarius;
    assert(!BodyUse::from(f).allows(Net));
    f.start(Thrust, 0, !hero);
    for (int i = 0; i < 3; ++i) f.receive(Slash, Head, 1, 1, false);
    assert(f.headLost && !f.hp && !f.swing && !f.block);
    inactive(f);
    auto fall = edges.take(g.boutId, f, true, true);
    assert(fall.start && !fall.dropLeft && fall.dropWeapon);
    assert(fall.pelvisDown == 145 && fall.back[0] == 56 && fall.back[1] == 56);
    for (int i = 0; i < hz * 2; ++i) {
        auto again = edges.take(g.boutId, f, true, true);
        assert(!again.start && !again.dropLeft && !again.dropWeapon && !again.pelvisDown);
    }

    g.round();
    edges.reset(g.boutId);
    f.school = School::Retiarius;
    assert(BodyUse::from(f).allows(Net) && !BodyUse::from(f).guard);
    const float breath = BodyReaction::derive(f, 0, 0).breathing;
    f.receive(Thrust, Chest, 1, 1, false);
    assert(BodyReaction::derive(f, 0, 0).breathing > breath);
    for (int i = 0; i < hz * 14 && f.hp > 0; ++i) f.decay(1.f / hz);
    assert(f.trauma.ending == Condition::Incapacitated && !f.breath);
    inactive(f);
    fall = edges.take(g.boutId, f, false, true);
    assert(fall.start && !fall.dropLeft && fall.dropWeapon && fall.back[0] > 0);
}

static void interruption() {
    Fighter f;
    f.hp = 500;
    for (int i = 0; i < 4; ++i) {
        f.receive(Slash, Leg, 1, 1, false, i < 2 ? 0 : 1);
        if (i == 2) assert(f.hop > 0 && !f.bothLegsLost);
    }
    assert(!f.hop && f.bothLegsLost && f.trauma.descending());
    f.decay(.1f);
    const auto body = BodyReaction::derive(f, 0, 0);
    assert(body.low && !body.oneLeg && body.drop > 0);
    f.finish(Condition::Immediate);
    FallEdges edges;
    edges.reset(1);
    auto event = edges.take(1, f, true, true);
    assert(event.start && event.dropLeft && event.dropWeapon);
    assert(!event.back[0] && !event.back[1] && event.pelvisDown > 0 && event.pelvisDown < 145);
    for (bool mounted : {false, true}) {
        f = {};
        f.mounted = mounted;
        assert(BodyUse::from(f).step[1] == !mounted);
        f.grounded = !mounted;
        f.finish(Condition::Immediate);
        edges.reset(2);
        event = edges.take(2, f, false, false);
        assert(event.start && !event.dropLeft && !event.dropWeapon);
        assert(!event.pelvisDown && !event.back[0] && !event.back[1]);
    }
}

static void results(int hz) {
    const float dt = 1.f / hz;
    Game g;
    BoutResult gate;
    for (auto cause : {Condition::Immediate, Condition::Delayed, Condition::Incapacitated}) {
        gate.reset(g.boutId);
        assert(!gate.take(g).started());
        if (cause == Condition::Delayed) {
            g.a.hp = .001f;
            g.a.bleed = 1;
            g.b.finish(Condition::Immediate); // final hit and bleeding in one step
        } else {
            g.a.finish(cause);
        }
        assert(!gate.take(g).started());
        g.tick(dt, 0);
        assert(g.a.trauma.ending == cause);
        const auto result = gate.take(g);
        assert(result.started() && result.bout == g.boutId && result.phase == Defeat);
        assert(result.grandmother == (cause != Condition::Incapacitated));
        for (int i = 0; i < 2 * hz; ++i) {
            g.tick(dt, Light | Guard);
            const auto again = gate.take(g);
            assert(!again.started() && !again.grandmother && !g.a.swing && !g.a.block);
        }
        g.tick(dt, Restart);
        assert(g.phase == Fight && result.bout != g.boutId);
    }
    g.series = Series::Story;
    g.level = 7;
    g.round();
    gate.reset(g.boutId);
    assert(g.card.teams());
    FallEdges slots[9];
    for (auto& slot : slots) slot.reset(g.boutId);
    const int old = g.b.slot;
    g.b.finish(Condition::Immediate);
    g.tick(dt, 0);
    assert(g.b.slot != old && !gate.take(g).started() && g.phase == Fight);
    const auto* removed = g.bySlot(old);
    assert(removed && slots[old].take(g.boutId, *removed, true, true).dropWeapon);
    assert(!slots[g.b.slot].take(g.boutId, g.b, true, true).start);
    for (auto& lane : g.lanes) lane.rival.finish(Condition::Incapacitated);
    g.b.finish(Condition::Incapacitated);
    g.tick(dt, 0);
    auto reward = gate.take(g);
    assert(reward.phase == Reward && !reward.grandmother && !gate.take(g).started());
    g.level = StoryLength;
    g.round();
    g.b.finish(Condition::Immediate);
    g.tick(dt, 0);
    assert(!gate.take(g).started()); // not armed for this bout
    gate.reset(g.boutId);
    auto won = gate.take(g);
    assert(won.phase == Champion && !won.grandmother);
    for (int i = 0; i < hz; ++i) g.tick(dt, 0);
    g.tick(dt, ContinueRun);
    assert(g.phase == Reward && !gate.take(g).started());
}

int main() {
    interruption();
    for (int hz : {30, 60, 120}) {
        for (bool hero : {true, false}) {
            balance(hz, hero);
            equipment(hz, hero);
        }
        results(hz);
        std::printf("D07 %d Hz: both sides, support, single gear drops, 3 defeats, team and finale passed\n", hz);
    }
}
