#include "../Source/BBAEBIUS/ArmorResponse.h"
#include "../Source/BBAEBIUS/GladiatorGear.h"
#include "../Source/BBAEBIUS/Harness.h"
#include <cassert>
#include <cstdio>
#include <cmath>

using namespace Sand;

static void exercise(const Mesh& rest, ArmorPart part, V target, V normal, float clearance) {
    Mesh bent;
    ArmorResponse damage;
    damage.equip(7, 101, part);
    V point{};
    float nearest = 100;
    for (int i = 0; i < rest.size; ++i) {
        const V p = rest.data[i].p;
        const float d = (p-target).len();
        if (d < nearest) {
            nearest = d;
            point = p;
        }
    }
    Contact hit;
    hit.time = .5f;
    hit.point = point;
    hit.normal = normal;
    hit.relative = normal * -6;
    hit.shield = part == ArmorPart::Shield;
    assert(damage.strike(7, 101, 1, hit, .8f));
    const auto initial = damage.sample(point, clearance);
    assert(initial.offset.len() > 0 && initial.wear > 0);
    assert(!damage.strike(7, 101, 1, hit, 1));
    assert(!damage.strike(7, 102, 2, hit, 1));
    assert(!damage.strike(6, 101, 2, hit, 1));
    assert(damage.sample(point, clearance).wear == initial.wear);
    for (unsigned n = 2; n <= 16; ++n) assert(damage.strike(7, 101, n, hit, .8f));
    const auto peak = damage.sample(point, clearance);
    assert(peak.wear > initial.wear && peak.offset.len() > initial.offset.len());
    assert(damage.sample(point, 0).offset.len() == 0);
    assert(damage.sample(point, .0006f).offset.len() <= .000601f);
    assert(damage.sample(point + Up, clearance).wear == 0);

    damage.equip(8, 101, part);
    assert(damage.sample(point, clearance).wear == peak.wear);
    assert(!damage.strike(7, 101, 17, hit, 1));
    assert(damage.rebuild(rest, bent, clearance));
    assert(bent.size == rest.size);
    int affected = 0, worn = 0;
    float maxShift = 0;
    for (int i = 0; i < rest.size; i += 3) {
        const Vertex* src = rest.data+i;
        const Vertex* dst = bent.data+i;
        const V n0 = cross(src[1].p-src[0].p, src[2].p-src[0].p);
        const V n1 = cross(dst[1].p-dst[0].p, dst[2].p-dst[0].p);
        if (n0.len() > 1.e-10f) assert(dot(n0,n1) > 0);
        for (int j = 0; j < 3; ++j) {
            V delta = dst[j].p - src[j].p;
            const float shift = delta.len();
            assert(std::isfinite(dst[j].n.len()) && shift <= clearance + .000001f);
            if (part == ArmorPart::Shield) {
                const V p = src[j].p;
                if (p.z <= .025f || std::hypot(p.x,p.y) <= .135f)
                    assert(shift == 0 && src[j].color == dst[j].color);
                assert(delta.z <= 0);
            }
            if (shift > .00001f) ++affected;
            if (src[j].color != dst[j].color) ++worn;
            maxShift = fmaxf(maxShift, shift);
        }
    }
    assert(affected > 0 && worn > 0 && affected < rest.size / 2);
    // Duplicate callbacks cannot turn a rejected contact into a second hit.
    assert(!damage.strike(8, 101, 1, hit, 0));
    assert(!damage.strike(8, 101, 1, hit, 1));
    assert(!damage.rebuild(bent, bent, clearance));
    assert(damage.rebuild(rest, bent, 0));
    for (int i = 0; i < rest.size; ++i) assert((bent.data[i].p-rest.data[i].p).len() == 0);
    damage.equip(8, 102, part);
    assert(damage.sample(point, clearance).wear == 0);
    assert(!damage.strike(8, 101, 18, hit, 1));
    hit.relative = normal * 3;
    assert(!damage.strike(8, 102, 1, hit, 1));
    std::printf("%d triangles, %d moved corners, %.3f mm max\n",
                rest.size / 3, affected, maxShift * 1000);
}

static void boundaries() {
    ArmorResponse armor;
    armor.equip(5, 12, ArmorPart::Cuirass);
    Contact hit;
    hit.time = 1;
    hit.normal = {1,0,0};
    hit.relative = {-4,0,0};
    hit.zone = Leg;
    assert(!armor.strike(5, 12, 1, hit, 1));
    hit.zone = Chest;
    hit.shield = true;
    assert(!armor.strike(5, 12, 2, hit, 1));
    hit.shield = false;
    for (int i = 0; i < ArmorResponse::Capacity; ++i) {
        hit.point = {.2f, (i%8)*.03f, (i/8)*.03f};
        assert(armor.strike(5, 12, i+3, hit, 1));
    }
    const auto original = armor.sample({.2f,0,0},.01f);
    hit.point = {.2f,-.07f,0};
    assert(!armor.strike(5, 12, 60, hit, 1));
    assert(original.wear == armor.sample({.2f,0,0},.01f).wear);
    assert(original.offset.len() <= .001801f);
    assert(armor.sample({-.2f,0,0},.01f).wear == 0);
}

int main() {
    boundaries();
    for (int style = -1; style < 5; ++style) {
        Mesh shield, chest;
        secondaryGear(shield, School::Open, style);
        Harness::cuirass(chest, true, style);
        exercise(shield, ArmorPart::Shield, {.2f,.02f,.112f}, Up, .006f);
        exercise(chest, ArmorPart::Cuirass, {.24f,.08f,.18f}, {1,0,0}, .002f);
    }
    for (School school : {School::Murmillo, School::Secutor, School::Thraex}) {
        Mesh gear;
        secondaryGear(gear, school, 0);
        exercise(gear, ArmorPart::Shield, {.2f,.12f,.13f}, Up, .004f);
    }
}
