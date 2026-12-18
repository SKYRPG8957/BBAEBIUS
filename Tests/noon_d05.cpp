#include "../Source/BBAEBIUS/Duel.h"
#include "../Source/BBAEBIUS/HeadImpactClock.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <limits>

using namespace Sand;

static void timing(int hz) {
    const double dt = 1.0 / hz;
    HeadImpactClock clock;
    clock.reset(1);
    assert(clock.hit(1, 1, 1, 0, 900));
    assert(clock.pending() && clock.remaining == 600);
    for (int frame = 0; frame < hz * 600; ++frame)
        assert(!clock.advance(1, dt, true, true));
    assert(clock.remaining == 600);
    assert(!clock.advance(1, 0, false, true));
    assert(!clock.advance(1, -dt, false, true));
    assert(!clock.advance(1, std::numeric_limits<double>::infinity(), false, true));
    for (int frame = 1; frame < hz * 600; ++frame) {
        assert(!clock.hit(1, 1, 1, 0, 0));
        assert(!clock.advance(1, dt, false, true));
    }
    assert(clock.advance(1, dt, false, true));
    assert(!clock.advance(1, dt, false, true));
    assert(!clock.hit(1, 2, 1, 0, 0));
    assert(clock.phase == HeadImpactClock::Phase::Collapsed);
    clock.reset(2);
    assert(!clock.hit(1, 3, 1, 0, 1));
    assert(clock.phase == HeadImpactClock::Phase::Clear);
    assert(clock.hit(2, 1, 1, 1, 5));
    assert(!clock.pending() && clock.stagger < 1 && clock.stagger > 0);
    assert(clock.hit(2, 2, 1, 1, 5) && clock.pending());
    assert(clock.hit(2, 3, 1, 0, 10) && clock.remaining == 5);
    assert(clock.hit(2, 4, 1, 0, 1) && clock.remaining == 1);
    assert(!clock.advance(2, dt, false, false));
    assert(!clock.advance(2, 10, false, true));
    assert(!clock.hit(2, 5, 1, 0, 0));
    clock.reset(3);
    assert(clock.hit(3, 1, .25f, 0, 0));
    assert(!clock.advance(3, 4, false, true));
    assert(clock.phase == HeadImpactClock::Phase::Clear);
    clock.reset(4);
    assert(!clock.hit(4, 1, 1, 0, -1));
    assert(!clock.hit(4, 2, 1, 0, std::numeric_limits<double>::quiet_NaN()));
    assert(clock.hit(4, 3, 1, 0, 0));
    assert(!clock.advance(4, dt, true, true));
    assert(clock.advance(4, dt, false, true));
    // Match Game::tick's float substeps as well as the double precision case.
    clock.reset(5);
    assert(clock.hit(5, 1, 1, 0, 600));
    int triggers = 0;
    for (int frame = 1; frame <= 600 * hz; ++frame) {
        float left = 1.f / hz;
        while (left > 0) {
            const float step = fminf(left, 1.f/90);
            if (clock.advance(5, step, false, true)) {
                assert(frame == 600 * hz);
                ++triggers;
            }
            left -= step;
        }
    }
    assert(triggers == 1);
    std::printf("%d Hz: single collapse at 600 s, pause + reset OK\n",hz);
}

static void duel(bool hero, bool both) {
    Game g;
    auto& victim = hero ? g.a : g.b;
    victim.start(Slash, 1, !hero);
    victim.block = true;
    HeadImpactClock timer;
    timer.reset(g.boutId);
    assert(timer.hit(g.boutId, 1, 1, 0, .25));
    assert(timer.advance(g.boutId, .3, false, true));
    victim.finish(Condition::Incapacitated);
    if (both) g.a.finish(Condition::Delayed);
    assert(!victim.hp && !victim.block && !victim.swing && !victim.freeToAct());
    g.tick(.01f, Light | Guard);
    const bool win = !hero && !both;
    assert(g.phase == (win ? Reward : Defeat));
    const int gold = g.purse.gold;
    assert(gold == (win ? 100 : 0));
    for (int i = 0; i < 120; ++i) {
        assert(!timer.advance(g.boutId, .01, false, false));
        g.tick(.01f, Light | Guard);
        assert(!victim.swing && !victim.block && gold == g.purse.gold);
    }
    g.round();
    timer.reset(g.boutId);
    assert(g.a.hp && g.b.hp && !timer.pending());
}

int main() {
    for (int hz : {30,60,120}) timing(hz);
    duel(false, false);
    duel(true, false);
    duel(false, true);
}
