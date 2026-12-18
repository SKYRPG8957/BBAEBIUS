#include "../Source/BBAEBIUS/WoundResponse.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

using namespace Sand;

static Contact sample(int zone, bool right, V relative = {-6,0,0}) {
    Contact c;
    c.time = .5f;
    c.bone = 7;
    c.zone = zone;
    c.point = {.05f, right ? .16f : -.16f, 0};
    c.normal = {2,0,0};
    c.relative = relative;
    c.right = right;
    return c;
}

static void geometry(int zone, bool right) {
    Fighter f;
    WoundResponse wounds;
    wounds.reset(12);
    auto c = sample(zone, right);
    auto hit = [&](unsigned id, Move move, float strength, float armor = 0.f) {
        return wounds.record(12, id, f, c, move, strength, armor);
    };
    const auto first = hit(1, Slash, .95f);
    assert(first.kind == WoundKind::Cut && !first.reopened);
    assert(first.right == right && first.zone == zone && first.bone == 7);
    assert((first.point - c.point).len() < .00001f);
    assert(std::abs(first.normal.len()-1) < .00001f);
    assert(std::abs(first.tangent.len()-1) < .00001f);
    assert(std::abs(dot(first.normal, first.tangent)) < .00001f);
    assert(!hit(1, Slash, 1).valid());
    auto second = hit(2, Thrust, .85f);
    assert(second.kind == WoundKind::Puncture && second.reopened);
    assert(second.severity > first.severity && wounds.count == 1);
    assert(!hit(1, Swing, 1).valid());
    c.point.z += .20f;
    const auto bruised = hit(3, Smash, 1);
    assert(bruised.kind == WoundKind::Bruise && !bruised.reopened);
    assert(bruised.swelling > 0 && wounds.count == 2);
    c.bone = 8;
    const auto armored = hit(4, Slash, .95f, .9f);
    assert(armored.severity < first.severity && !armored.reopened);
    c.relative = {-.35f,-6,0};
    c.point.z = 0;
    const auto skim = hit(5, Slash, .55f);
    assert(skim.kind == WoundKind::Graze && skim.severity < first.severity);
    assert(skim.right == first.right && skim.tangent.y < -.99f);
    c.right = !right;
    c.relative = {-4,3,0};
    auto opposite = hit(6, Slash, .6f);
    assert(!opposite.reopened && opposite.right != first.right);
    c.normal = {-1,0,0};
    c.relative = {5,0,0};
    assert(!hit(7, Thrust, 1).reopened);
    const float deep = wounds.marks[0].severity;
    const auto light = hit(8, Slash, .05f);
    assert(light.reopened && light.severity >= deep && light.severity <= 1);
    c.relative = {-5,0,0};
    assert(!hit(9, Slash, 1).valid());
    assert(!hit(10, Net, 1).valid());
    assert(f.hp == 100 && f.bleed == 0 && f.trauma.shock == 0);
}

static void latch(int hz) {
    Fighter f;
    WoundResponse wounds;
    wounds.reset(1);
    auto c = sample(Arm, false);
    c.shield = true;
    assert(!wounds.record(1, 1, f, c, Slash, 1, 0).valid());
    c.shield = false;
    assert(!wounds.record(1, 1, f, c, Slash, 1, 0).valid());
    int events = 0;
    for (int i = 0; i < 2 * hz; ++i)
        events += wounds.record(1, 2, f, c, Swing, 1, 0).valid();
    assert(events == 1 && wounds.count == 1);
    f.severed = true;
    assert(!wounds.record(1, 3, f, c, Slash, 1, 0).valid());
    f.severed = false;
    f.finish(Condition::Immediate);
    assert(!wounds.record(1, 4, f, c, Slash, 1, 0).valid());
    wounds.reset(2);
    f = Fighter{};
    assert(!wounds.record(1, 5, f, c, Slash, 1, 0).valid());
    assert(wounds.count == 0);
    c.normal = {};
    assert(!wounds.record(2, 1, f, c, Thrust, 1, 0).valid());
    c = sample(Leg, true);
    for (int i = 0; i < 100; ++i) {
        c.point.z = i * .1f;
        assert(wounds.record(2, i+2, f, c, Bash, .7f, 0).valid());
    }
    assert(wounds.count == WoundResponse::Capacity);
    const int peak = wounds.count;
    // A full history must not carry over a point, serial, or hit strength.
    wounds.reset(3);
    assert(wounds.bout == 3 && !wounds.count && !wounds.lastContact);
    for (const auto& mark : wounds.marks) {
        assert(!mark.valid() && mark.bone == -1 && !mark.right && !mark.foot);
        assert(!mark.severity && !mark.swelling && !mark.reopened);
    }
    assert(!wounds.record(2, 102, f, c, Bash, .7f, 0).valid());
    const auto next = wounds.record(3, 1, f, c, Slash, .7f, 0);
    assert(next.valid() && !next.reopened && wounds.count == 1);
    std::printf("%d Hz: 1 event from %d callbacks, %d marks max, reset OK\n", hz, 2*hz, peak);
}

int main() {
    for (int zone : {Chest, Arm, Leg, Head})
        for (bool right : {false, true}) geometry(zone, right);
    for (int hz : {30, 60, 120}) latch(hz);
}
