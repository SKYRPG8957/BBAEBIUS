#include "../Source/BBAEBIUS/ContactDrops.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

using namespace Sand;

static void socketTrace(int hz, int zone, bool right, bool separated, bool player) {
    Game game;
    ContactDrops drops;
    Fighter& actor = player ? game.a : game.b;
    actor.hp = 300;
    const float dt = 1.f / hz;
    const int side = right ? 1 : 0;
    if (separated && right) {
        assert(zone == Leg);
        actor.loseFoot(true);
    } else {
        actor.receive(Slash, zone, 1, .4f, false, side);
        if (separated) actor.receive(Slash, zone, 1, 1, false, side);
    }
    assert((actor.severed || actor.legLost || actor.ankle) == separated);
    const float hp = actor.hp;
    const auto seed = game.rng.seed;
    int called = 0;
    V socket{1, right ? .4f : -.4f, zone == Arm ? 1.25f : .74f};
    auto anchor = [&](const Fighter& target, int part, bool flank) {
        assert(&target == &actor && part == zone && flank == right);
        ++called;
        return socket;
    };
    for (int frame = 0; frame < hz * 2; ++frame) {
        if (frame == hz) actor.receive(Swing, Chest, 1, 0);
        const int first = game.count;
        game.dripFrom(actor, dt);
        drops.align(game, dt, 0, anchor);
        if (game.count > first) {
            assert((game.dust[first].p - socket).len() < .00001f);
            assert(!game.dust[first].dripOwner);
        }
        socket.x += dt;
        drops.align(game, 0, 0, anchor);
        assert(called == game.count);
    }
    assert(called >= 8 && called <= 17 && drops.cursor == called);
    assert(game.dust[0].p.x == 1 && actor.hp == hp - Rules[Swing][1].hp);
    assert(game.rng.seed == seed);
    actor.finish(Condition::Delayed);
    actor.drip = 0;
    game.dripFrom(actor, dt);
    assert(game.count == called && !actor.freeToAct());
    game.round();
    drops.align(game, dt, 0, anchor);
    assert(drops.cursor == 0 && drops.marks[0].life == 0);
}

static void ownershipAndBudget() {
    Game game;
    ContactDrops drops;
    game.a.bleed = 8;
    game.a.severed = true;
    game.a.legLost = game.a.bothLegsLost = true;
    const V firstPoint{7, 8, 1};
    game.burst(firstPoint, 1, 1);
    int calls = 0;
    auto socket = [&](const Fighter&, int zone, bool right) {
        const int index = calls++ % 3;
        assert(zone == (index == 0 ? Arm : Leg) && right == (index == 2));
        return V{1, right ? 1.f : -1.f, 1};
    };
    for (int i = 0; i < 40; ++i) {
        game.dripFrom(game.a, .12f);
        drops.align(game, .12f, 0, socket);
    }
    assert(calls == 120 && drops.cursor == 24);
    assert((game.dust[0].p-firstPoint).len() == 0);
    game.dripFrom(game.a, .12f);
    game.a.finish(Condition::Immediate);
    game.dust[0].dripOwner = 11;
    drops.align(game, .12f, 0, socket);
    assert(calls == 120 && !game.dust[0].life);
    for (const auto& particle : game.dust) assert(!particle.dripOwner);
}

static void resetHistory() {
    Game game;
    ContactDrops drops;
    for (bool newBout : {false, true}) {
        game.roundTime = 2;
        drops.frame(game, {}, {}, 0, 0);
        drops.cursor = 95;
        for (auto& mark : drops.marks) mark.life = 6;
        for (auto& outlet : drops.outlets) outlet = {8, Arm, true};
        drops.frame(game, {}, {}, 0, 0);
        assert(drops.cursor == 95 && drops.outlets[9].right && drops.marks[95].life == 6);
        if (newBout) {
            game.round();
            game.roundTime = 2; // equal timestamps, different bout
        } else {
            game.roundTime = .5f; // rewind without a new bout
        }
        drops.align(game, 0, 0, [](const Fighter&, int, bool) { return Up; });
        assert(drops.bout == game.boutId && drops.previous == game.roundTime && !drops.cursor);
        for (const auto& mark : drops.marks) assert(!mark.life);
        for (const auto& outlet : drops.outlets)
            assert(!outlet.intensity && !outlet.right && outlet.zone == Chest);
    }
}

static ContactDrops::Stain ground(float water, int hz) {
    Game game;
    ContactDrops drops;
    game.climate.water = water;
    game.a.bleed = 8;
    game.a.severed = true;
    game.a.stride = {1,0,0};
    game.a.speed = 2;
    const float dt = 1.f / hz;
    game.dripFrom(game.a, dt);
    const V arm{0,0,1.3f};
    drops.frame(game, arm, {}, dt, .1f);
    const auto before = drops.marks[0];
    assert(before.age < 0 && before.position.x > .4f);
    assert(std::abs(before.position.z - .103f) < .00001f);
    for (int n = 0; n < hz; ++n) drops.frame(game, {}, {}, dt, .1f);
    const auto landed = drops.marks[0];
    assert(landed.age > 0 && landed.life > 0);
    drops.frame(game, {}, {}, 13, .1f);
    assert(drops.marks[0].life == 0);
    return landed;
}

int main() {
    ownershipAndBudget();
    resetHistory();
    for (int hz : {30,60,120}) {
        for (bool player : {false,true}) {
            for (int zone : {Arm,Leg}) {
                for (bool right : {false,true}) {
                    socketTrace(hz, zone, right, false, player);
                    if (zone == Leg || !right) socketTrace(hz, zone, right, true, player);
                }
            }
        }
        const auto dry = ground(0, hz);
        const auto wet = ground(1, hz);
        assert(wet.radius > dry.radius && wet.life < dry.life);
        std::printf("%d Hz dry %.3f wet %.3f\n", hz, dry.radius, wet.radius);
    }
}
