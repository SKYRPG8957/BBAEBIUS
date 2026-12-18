#include "../Source/BBAEBIUS/BleedTrace.h"
#define BBAEBIUS_IMPACT_ORIGIN_ONLY
#include "../Source/BBAEBIUS/Performer.inl"
#undef BBAEBIUS_IMPACT_ORIGIN_ONLY
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <string_view>

using namespace Sand;

static Contact hit(int zone, bool right, float x = .02f) {
    Contact c;
    c.zone = zone; c.right = right; c.bone = 10 + 2 * zone + int(right);
    c.time = .25f; c.point = {x, right ? .031f : -.031f, .08f};
    c.normal = {1,0,0}; c.relative = {-7,1,0};
    return c;
}

static void firstDrip() {
    Game game;
    BleedTrace trace;
    trace.reset(game.boutId);
    Fighter& f = game.a;
    const Fighter before = f;
    const auto d = f.receive(Slash, Arm, 1, .4f, false, 1);
    assert(trace.record(game, game.boutId, 1, before, f, hit(Arm, true), Slash, d, 1, 0).valid());
    assert(f.bleedingZone == Arm && f.lastSide == 1 && f.bleed > 0);
    f.receive(Swing, Chest, 1, 0, false);
    game.dripFrom(f, 1.f / 60);
    ContactDrops drops;
    // Reproduce the missing side on the unmodified CP03 path first.
    Game legacy = game;
    ContactDrops old;
    bool flipped = false;
    old.align(legacy, 0, 0, [&](const Fighter&, int zone, bool right) {
        flipped = zone == Arm && !right;
        return Up;
    });
    assert(old.cursor == 1);
    std::printf("Untracked first right-arm drip mapped left: %d\n", int(flipped));
    trace.align(drops, game, 0, 0, [&](const Fighter&, const WoundMark& mark) {
        assert(mark.zone == Arm && mark.right);
        return Up;
    });
    assert(drops.cursor == 1);
}

static void moving(int hz, bool hero, int zone, bool right, float charge) {
    Game g;
    ContactDrops drops;
    BleedTrace trace;
    trace.reset(g.boutId);
    auto& f = hero ? g.a : g.b;
    f.hp = f.maxHp = 500;
    const auto before = f;
    const auto c = hit(zone, right);
    const float d = f.receive(Slash, zone, 1, charge, false, int(right));
    const auto first = trace.record(g, g.boutId, 1, before, f, c, Slash, d, 1, 0);
    assert(first.valid() && !first.reopened && first.right == right);
    assert(!trace.record(g, g.boutId, 1, before, f, c, Slash, d, 1, 0).valid());
    // A second contact can arrive before the first drop. Change the last
    // side while retaining the opening cut's zone, bone and local point.
    const auto cut = f;
    const auto bruise = hit(zone == Chest ? Arm : Chest, !right);
    float b = f.receive(Swing, bruise.zone, 1, 0, false, int(!right));
    assert(trace.record(g, g.boutId, 2, cut, f, bruise, Swing, b, 1, 0).kind == WoundKind::Bruise);
    const auto hp = f.hp;
    const unsigned seed = g.rng.seed;
    const float dt = 1.f / hz;
    int calls = 0;
    V start{};
    for (int i = 0; i < 2 * hz; ++i) {
        const auto forward = dir(i * dt * 2);
        const V base{i * dt, right ? .4f : -.4f, 1.2f};
        const V point = base + forward * c.point.x + forward.right() * c.point.y + Up * c.point.z;
        const int oldCount = g.count;
        g.dripFrom(f, dt);
        const auto resolve = [&](const Fighter& source, const WoundMark& m) {
            assert(&source == &f && m.bone == c.bone && m.zone == zone && m.right == right);
            const auto site = ImpactSite::select(m.zone, m.right);
            if (zone == Arm) assert(std::string_view(site.bone) == (right ? "lowerarm_r" : "lowerarm_l"));
            if (zone == Leg) assert(std::string_view(site.bone) == (right ? "calf_r" : "calf_l"));
            ++calls;
            return base + forward * m.point.x + forward.right() * m.point.y + Up * m.point.z;
        };
        trace.align(drops, g, dt, 0, resolve);
        trace.align(drops, g, 0, 0, resolve);
        assert(calls == g.count);
        if (g.count > oldCount) {
            if (!i) start = point;
            assert((g.dust[oldCount].p - point).len() < .00001f);
        }
        // No physics step here: re-rendering must not tow a released particle.
        assert((g.dust[0].p - start).len() < .00001f);
    }
    assert(calls >= 8 && calls <= 10 && drops.cursor == calls);
    assert(f.hp == hp && f.bleed == .65f && g.rng.seed == seed);
}

static void followup() {
    Game g;
    BleedTrace trace;
    trace.reset(g.boutId);
    auto& f = g.a;
    f.hp = 2000;
    unsigned serial = 0;
    auto take = [&](Contact c, Move move, float charge, float power = 1.f) {
        auto prev = f;
        float d = f.receive(move, c.zone, power, charge, c.shield, int(c.right), c.foot);
        return trace.record(g, g.boutId, ++serial, prev, f, c, move, d, power, 0);
    };
    auto arm = hit(Arm, true);
    assert(take(arm, Slash, .4f).valid());
    assert(take(arm, Slash, .6f).reopened);
    assert(take(hit(Arm, false), Slash, 0, .1f).kind == WoundKind::Graze);
    assert(trace.origin(g, f, Arm, false).right);
    // A confirmed block consumes the serial, even with a second body callback.
    auto guard = hit(Chest, false);
    guard.shield = true;
    f.shieldDelay = 0; f.block = true;
    const float bleed = f.bleed;
    assert(!take(guard, Slash, .4f).valid() && f.bleed == bleed);
    guard.shield = false;
    assert(!trace.record(g, g.boutId, serial, f, f, guard, Slash, .8f, 1, 0).valid());
    assert(trace.origin(g, f, Arm, false).right);
    f.block = false;
    for (int i = 0; i < 17; ++i) take(hit(Chest, false), Slash, .4f);
    assert(f.bleed == 11);
    for (bool right : {true, false}) {
        const auto leg = hit(Leg, right, right ? .11f : -.06f);
        assert(take(leg, Slash, .4f).valid());
        assert(f.bleed == 11);
        const auto origin = trace.origin(g, f, Leg, !right);
        assert(origin.right == right && origin.point.x == leg.point.x);
    }
    const unsigned bout = g.boutId;
    g.round();
    g.a.bleed = 11; g.a.bleedingZone = Leg;
    assert(!trace.origin(g, g.a, Leg, true).valid());
    trace.reset(g.boutId);
    assert(!trace.record(g, bout, 100, g.a, g.a, arm, Slash, 1, 1, 0).valid());
    assert(!trace.record(g, g.boutId, 1, g.a, g.a, arm, Slash, -1, 1, 0).valid());
    assert(!trace.origin(g, g.a, Leg, false).valid());
}

static void rosterAndEdges() {
    Game g;
    g.series = Series::Story; g.level = 7; g.round();
    assert(g.card.teams());
    BleedTrace trace;
    ContactDrops drops;
    trace.reset(g.boutId);
    auto tag = [&](Fighter& f) {
        const int id = &f == &g.a ? 0 : f.slot + 1;
        f.armor = 0; f.hp = 500;
        const Fighter before = f;
        const auto c = hit(Arm, id % 2 != 0, .01f * id);
        const auto d = f.receive(Slash, Arm, 1, .4f, false, int(c.right));
        assert(trace.record(g, g.boutId, 1, before, f, c, Slash, d, 1, 0).valid());
        g.dripFrom(f, .01f);
    };
    tag(g.a); tag(g.b);
    for (auto& pair : g.lanes) { tag(pair.ally); tag(pair.rival); }
    g.swapFocus(g.lanes[2]);
    unsigned seen = 0;
    trace.align(drops, g, 0, 0, [&](const Fighter& f, const WoundMark& mark) {
        const int id = &f == &g.a ? 0 : f.slot + 1;
        assert(mark.valid() && mark.right == bool(id % 2) && mark.point.x == .01f * id);
        seen |= 1u << id;
        return Up;
    });
    assert(seen == 1023 && drops.cursor == 10);
    Fighter unknown = g.b;
    assert(!trace.origin(g, unknown, Arm, true).valid());

    auto& f = g.a;
    f.receive(Slash, Arm, 1, 1, false, 0);
    for (int i = 0; i < 4; ++i) f.receive(Slash, Leg, 1, 1, false, i / 2);
    assert(f.severed && f.bothLegsLost);
    f.drip = 0;
    g.dripFrom(f, .01f);
    int edges = 0;
    trace.align(drops, g, 0, 0, [&](const Fighter& owner, const WoundMark& m) {
        assert(&owner == &f && !m.valid());
        edges |= 1 << ImpactSite::select(m.zone, m.right).slot;
        return Up;
    });
    assert(edges == ((1 << Arm) | (1 << Leg) | (1 << ImpactSite::RightLeg)));
    f.drip = 0;
    g.dripFrom(f, .01f);
    f.finish(Condition::Immediate);
    trace.align(drops, g, 0, 0, [](const Fighter&, const WoundMark&) {
        assert(false); return Up;
    });
    assert(drops.cursor == 13);
}

static int fallDrip(int hz, int zone, bool right, bool hero) {
    Game g;
    g.field = true;
    g.round();
    Fighter& f = hero ? g.a : g.b;
    Fighter& source = hero ? g.b : g.a;
    f.hp = 500; f.armor = 0;
    source.school = School::Open; source.power = 1; source.weapon = 0;
    source.mounted = f.mounted = false;
    source.topple(1);
    const auto before = f;
    auto c = hit(zone, right);
    c.time = .5f; c.velocity = c.closing = 7; c.relative = {-7,0,0}; c.blade = .98f;
    const V offset{0,0,1.2f};
    c.point = c.point + offset;
    assert(g.fallHit(source, f, c) && f.bleed > 0);
    assert(!g.fallHit(source, f, c));
    c.point = c.point - offset;
    BleedTrace trace;
    trace.reset(g.boutId);
    assert(trace.record(g, g.boutId, 1, before, f, c, Slash, g.impact, contactWeight(c), 0).valid());
    f.receive(Swing, zone == Chest ? Arm : Chest, 1, 0, false);
    g.dripFrom(f, 1.f / hz);
    ContactDrops tracked, legacy;
    Game copy = g;
    int wrong = 0;
    legacy.align(copy, 0, 0, [&](const Fighter&, int, bool side) {
        wrong += side != right;
        return Up;
    });
    trace.align(tracked, g, 0, 0, [&](const Fighter&, const WoundMark& m) {
        assert(m.valid() && m.zone == zone && m.right == right);
        return m.point + offset;
    });
    assert(tracked.cursor == 1 && legacy.cursor == 1);
    return wrong;
}

int main() {
    firstDrip();
    followup();
    rosterAndEdges();
    for (int hz : {30,60,120}) {
        int wrong = 0;
        for (bool hero : {true,false}) for (int zone : {Arm,Leg,Chest,Head})
            for (bool right : {false,true}) {
                for (float charge : {.4f,1.f}) moving(hz, hero, zone, right, charge);
                wrong += fallDrip(hz, zone, right, hero);
            }
        std::printf("D09 %d Hz: 32 moving sources, fallHit side errors %d/16 -> 0/16\n", hz, wrong);
    }
}
