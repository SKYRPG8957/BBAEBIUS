#include "../Source/BBAEBIUS/LookTurn.h"
#include "../Source/BBAEBIUS/CameraTuning.h"
#include "../Source/BBAEBIUS/DirectionLive.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

using namespace Sand;

static bool closeTo(float a, float b) { return std::fabs(a-b) < .00001f; }

static void range() {
    using F = std::numeric_limits<float>;
    assert(lookTurn(0.f) == 0.f && lookTurn(-0.f) == 0.f);
    assert(lookTurn(F::quiet_NaN()) == 0.f);
    const float limit = F::max()/1.5f;
    for (float sign : {-1.f, 1.f}) {
        assert(lookTurn(sign*F::infinity()) == 0.f);
        assert(lookTurn(sign*F::max()) == 0.f);
        assert(lookTurn(sign*std::nextafter(limit, F::max())) == 0.f);
        assert(lookTurn(sign*limit) == sign*F::max());
        for (float delta : {1.e-8f, .001f, .27f, 1.21f, 8.f*Tau, 1.e30f}) {
            assert(lookTurn(sign*delta) == sign*1.5f*delta);
            assert(lookTurn(-delta) == -lookTurn(delta));
        }
    }

    using K = CameraTuning::Value;
    for (bool linked : {false, true}) {
        CameraTuning tune;
        tune.link(linked);
        float last = 0;
        for (int x=1; x<=1000; ++x) {
            tune.set(K::X,x);
            tune.flipX=false;
            const auto raw = tune.look(1,1,false);
            const float turn = lookTurn(raw.yaw);
            assert(turn > last && std::fabs(turn-last-.000015f) < 1.e-8f);
            assert(closeTo(raw.pitch,-.00001f*(linked ? x : 300)));
            tune.flipX=true;
            const auto flipped = tune.look(1,1,false);
            assert(lookTurn(flipped.yaw) == -turn && flipped.pitch == raw.pitch);
            last = turn;
        }
    }
}

static Game enter(bool first) {
    Game g;
    g.field=g.playerView=true;
    g.climate.forced=Climate::Clear;
    g.round();
    g.firstView=first;
    return g;
}

// Model the proposed ArenaMode call site. DirectionLive sees the original deltas.
static bool sample(Game& g, DirectionLive& blade, CameraTuning::Delta look,
                   int keys, float dt, bool faster) {
    if (blade.input(g, keys, dt, look.yaw/.003f, -look.pitch/.003f, true)) return true;
    g.rotateView(faster ? lookTurn(look.yaw) : look.yaw, look.pitch);
    return false;
}

static void compare(int hz, bool first) {
    CameraTuning tune;
    const float dt=1.f/hz;
    for (float sign : {-1.f, 1.f}) {
        Game old=enter(first), fast=old, matched=old;
        DirectionLive a,b,c;
        for (int i=0; i<hz; ++i) {
            const auto look=tune.look(sign*300/hz,25.f/hz,false);
            assert(!sample(old,a,look,0,dt,false));
            assert(!sample(fast,b,look,0,dt,true));
            const auto shorter=tune.look(sign*200/hz,25.f/hz,false);
            assert(!sample(matched,c,shorter,0,dt,true));
            assert(old.requestedCut == fast.requestedCut);
        }
        assert(closeTo(old.yaw,sign*.9f) && closeTo(fast.yaw,sign*1.35f));
        assert(closeTo(fast.elevation,-.075f) && fast.elevation == old.elevation);
        old.tick(dt,Guard);
        fast.tick(dt,Guard);
        assert(old.a.block && fast.a.block);
        assert(old.a.guardZone == Chest && fast.a.guardZone == Chest);
        assert(dot(old.a.face,old.forward()) > .9999f);
        assert(dot(fast.a.face,fast.forward()) > .9999f);
        assert(closeTo(dot(old.a.face,fast.a.face),std::cos(.45f)));

        // Moving the mouse two thirds as far restores the original facing.
        matched.tick(dt,Guard);
        assert(matched.a.block && matched.a.guardZone == old.a.guardZone);
        assert(closeTo(matched.yaw,old.yaw) && (matched.a.face-old.a.face).len() < .00001f);
    }

    // A 5-unit stroke crosses the selection threshold if amplified too early.
    for (int key : {int(Focus), int(Light)}) {
        if (key==Light && !first) continue;
        Game g=enter(first);
        DirectionLive blade;
        assert(sample(g,blade,tune.look(5,0,key==Focus),key,dt,true));
        assert(g.requestedCut == BladeLine::Free);
        assert(sample(g,blade,tune.look(5,0,key==Focus),key,dt,true));
        assert(g.requestedCut == (key==Focus?BladeLine::FromRight:BladeLine::FromLeft));
        assert(g.yaw == 0.f && g.elevation == 0.f);
    }

    for (float dy : {40.f,-120.f}) {
        Game guarded=enter(first);
        DirectionLive d;
        assert(!sample(guarded,d,tune.look(25,dy,false),Guard,dt,true));
        guarded.tick(dt,Guard);
        assert(guarded.a.block && guarded.a.guardZone == (dy>0 ? Head : Leg));
    }

    Game wrapped=enter(first);
    wrapped.rotateView(lookTurn(4.f*Tau+.5f),0.f);
    assert(closeTo(wrapped.yaw,.75f));
}

int main() {
    range();
    for (int hz : {30,60,120}) {
        for (bool first : {false,true}) compare(hz,first);
        std::printf("B03 %d Hz both views: |yaw| 0.90 -> 1.35, pitch -0.075, guard chest, facing delta 0.45 rad\n",hz);
    }
}
