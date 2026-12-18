#include "../Source/BBAEBIUS/Duel.h"
#include "../Source/BBAEBIUS/Hemorrhage.h"
#include "../Source/BBAEBIUS/BodyReaction.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

using namespace Sand;

struct Scenario {
    const char* label;
    int zone, hits;
    float charge, intensity;
};

static constexpr Scenario cases[] = {
    {"graze", Chest, 1, .25f, 0},
    {"cut", Chest, 1, .4f, .65f},
    {"three", Chest, 3, .4f, 1.95f},
    {"cap", Chest, 17, .4f, 11},
    {"deep", Chest, 1, 1, .65f},
    {"arm", Arm, 2, 1, 8},
    {"leg", Leg, 2, 1, 5.65f},
    {"legs", Leg, 4, 1, 8.65f}
};

static void compare(Scenario c, int hz) {
    Game game;
    Fighter& f = game.a;
    f.hp = f.maxHp = 500; // survive direct damage even at the 17-hit cap
    f.skill = .8f;
    Hemorrhage state;
    for (int hit = 0; hit < c.hits; ++hit) {
        const float depth = f.receive(Slash, c.zone, 1, c.charge);
        state = afterSlash(state, depth, f.bleed);
    }
    assert(std::abs(f.bleed - c.intensity) < .0001f);
    f.hp = 100;
    const bool lost = f.severed || f.legLost || f.ankle || f.bothLegsLost;
    const float dt = 1.f / hz;
    float oldHP = 100, oldWarmth = 100;
    for (int frame = 0; frame < hz * 8; ++frame) {
        oldHP -= f.bleed * dt;
        oldWarmth -= f.bleed * dt * .92f;
        const auto step = advanceHemorrhage(state, f.bleed, dt, lost);
        state = step.next;
        f.hp -= step.hpLoss;
        f.warmth -= step.warmthLoss;
        game.dripFrom(f, dt);
    }
    const float expected = c.intensity * (c.charge == 1 ? 8.f : 2.f);
    assert(std::abs(100 - f.hp - expected) < .005f);
    assert(std::abs(100 - f.warmth - expected * .92f) < .005f);
    assert(std::abs(oldHP - (100 - 8 * c.intensity)) < .005f);
    assert(std::abs(oldWarmth - (100 - 7.36f * c.intensity)) < .005f);
    if (c.intensity > 0) {
        assert(game.count > 0 && std::abs(f.bleed - c.intensity) < .0001f);
        assert(BodyReaction::derive(f, 0, 0).drop > 0);
    }
    if (c.charge < 1) assert(advanceHemorrhage(state, f.bleed, 1, lost).hpLoss < .00001f);
    std::printf("%3d %-6s %.5f/%.5f -> %.5f/%.5f\n", hz, c.label,
                100-oldHP, 100-oldWarmth, 100-f.hp, 100-f.warmth);
}

static void mixedHits(int hz) {
    auto state = afterSlash({}, .6f, .65f);
    assert(advanceHemorrhage(state, .65f, 0, false).next.secondsLeft == 8);
    assert(advanceHemorrhage(state, .65f, -1, false).hpLoss == 0);
    const auto first = advanceHemorrhage(state, .65f, 4, false);
    assert(std::abs(first.hpLoss - .975f) < .00001f);
    state = afterSlash(first.next, .8f, 1.30f);
    state = afterSlash(state, .6f, 1.95f);
    const auto single = advanceHemorrhage(state, 1.95f, 12, false);
    float total = 0;
    for (int i = 0; i < 12 * hz; ++i) {
        const auto part = advanceHemorrhage(state, 1.95f, 1.f / hz, false);
        total += part.hpLoss;
        state = part.next;
    }
    assert(std::abs(single.hpLoss - 9.75f) < .00001f);
    assert(std::abs(total - single.hpLoss) < .001f);
    assert(state.shallow == 0 && state.deep == .65f);
    assert(advanceHemorrhage(state, 0, 1, false).next.deep == 0);
    assert(advanceHemorrhage({}, 3.75f, 1, true).hpLoss == 3.75f);
}

static void directBleed(int hz) {
    // CP01 Tests/duel.cpp also sets both rates directly after a prior hit.
    Hemorrhage states[] = {{}, afterSlash({}, .6f, .65f)};
    for (const auto& state : states) {
        const auto loss = advanceHemorrhage(state, 8, 1.f / hz, false);
        assert(loss.hpLoss > .01f && std::abs(loss.hpLoss * hz - 8) < .00001f);
        assert(std::abs(loss.warmthLoss * hz - 7.36f) < .00001f);
        assert(advanceHemorrhage(loss.next, 8, 1, false).hpLoss == 8);
    }
    const auto faded = advanceHemorrhage(states[1], .65f, 9, false);
    assert(advanceHemorrhage(faded.next, .65f, 1, false).hpLoss == 0);
}

int main() {
    for (int hz : {30, 60, 120}) {
        for (auto c : cases) compare(c, hz);
        mixedHits(hz);
        directBleed(hz);
    }
}
