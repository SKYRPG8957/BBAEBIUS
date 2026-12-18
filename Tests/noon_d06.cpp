#include "../Source/BBAEBIUS/Fieldstone.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <limits>

using namespace Sand;

static void attachment(int hz) {
    const auto deep = impactLook(Slash, Chest, .95f, false, 1.6f);
    const auto shallow = impactLook(Slash, Chest, .4f, false, .4f);
    ImpactDetail detail;
    detail.reset(3);
    Contact hit;
    hit.time = .25f;
    hit.point = {.15f,.02f,.01f};
    hit.normal = {1,0,0};
    hit.bone = 9;
    hit.zone = Chest;
    assert(!detail.attach(3, 1, deep, hit, -1, 0));
    assert(!detail.attach(3, 2, shallow, hit, 9, .03f));
    assert(!detail.attach(3, 3, deep, hit, 10, .03f));
    assert(!detail.attach(3, 4, impactLook(Smash,Chest,1,false,1), hit, 9, .03f));
    assert(detail.attach(3, 5, deep, hit, 9, .03f));
    assert(!detail.attach(3, 5, deep, hit, 9, .03f));
    assert(detail.visible(hit, .04f));
    assert(!detail.visible(hit, .02f)); // too close to moving joint
    assert(!impactLook(Slash, 7, 1, false, 1).drops);
    Contact skin = hit;
    skin.point.x += .005f;
    assert(!detail.visible(skin, .05f));
    skin = hit;
    skin.normal = {-1,0,0};
    assert(!detail.visible(skin, .05f));
    skin = hit;
    skin.bone++;
    assert(!detail.visible(skin, .05f));
    detail.step(0);
    assert(detail.visible(hit, .04f));
    for (int i = 0; i < 4*hz; ++i) detail.step(1.f/hz);
    assert(!detail.visible(hit, .04f));
    detail.reset(4);
    assert(!detail.attach(3, 6, deep, hit, 9, .03f));
}

struct Grain { V P{}, Velo{}; float Age = 0; };

static void ground(int hz, float moisture) {
    ImpactDetail detail;
    detail.reset(1);
    Grain spray[112]{};
    int cursor = 111;
    Gravel::Surface floor;
    floor.water = moisture;
    const V at{.4f,.6f,0};
    const unsigned seed = 91;
    const V velocity{1,0,-5};
    assert(detail.land(1, seed, at, velocity, floor, spray, cursor) > 0);
    assert(detail.land(1, seed+1, at, velocity, floor, spray, cursor) == 0);
    detail.step(.13f);
    assert(detail.land(1, seed, at, velocity, floor, spray, cursor) == 0);
    assert(detail.land(1, seed+2, at+Up, velocity, floor, spray, cursor) == 0);
    assert(detail.land(1, seed+3, at, Up, floor, spray, cursor) == 0);
    const int count = (cursor+1)%112;
    assert(count == (moisture > 0 ? 5 : 8));
    const float dt = 1.f/hz;
    for (int n = 0; n < hz; ++n) {
        for (auto& g : spray) if (g.Age > 0) {
            const V before = g.P;
            g.P = g.P+g.Velo*dt;
            g.Velo.z -= 9.81f*dt;
            g.Age -= dt;
            if (g.P.z < 0) g.Age = 0;
            assert((g.P-before).len() > 0 && std::isfinite(g.P.len()));
        }
    }
    for (const auto& g : spray) assert(g.Age <= 0);
    assert(detail.land(1, seed+4, {0,0,std::numeric_limits<float>::quiet_NaN()},
                       velocity, floor, spray, cursor) == 0);
    floor.bridge = true;
    assert(detail.land(1, seed+5, {0,0,DeckZ}, velocity, floor, spray, cursor) == 0);
    floor.bridge = false;
    detail.reset(2);
    assert(detail.land(1, seed+6, at, velocity, floor, spray, cursor) == 0);
    assert(detail.land(2, 1, at, velocity, floor, spray, cursor) == count);
    std::printf("%d Hz water %.0f: %d ground grains cleared\n",hz,moisture,count);
}

int main() {
    for (int hz : {30,60,120}) {
        attachment(hz);
        ground(hz,0);
        ground(hz,1);
    }
}
