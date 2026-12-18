#include "../Source/BBAEBIUS/ArenaSurface.h"
#include <cassert>
#include <limits>

using Surface = Sand::ArenaSurface;
using Contact = Surface::Contact;
static_assert(Surface::gridBytes + sizeof(Surface) <= 4*1024*1024);

static bool near(float a, float b) { return std::abs(a-b) < 1e-5f; }

static Surface::Sample cycle(int hz) {
    Surface s;
    for (int frame = 0; frame < hz*6; ++frame) {
        if (frame == hz || frame == 3*hz) s.stamp(0, 0, Contact::Hoof);
        if (frame == 2*hz) s.stamp(0, 0, Contact::Foot);
        s.advance(1.f/hz, frame < 3*hz, frame >= 3*hz && frame < 5*hz);
    }
    auto local = s.sample(0,0), flat = s.sample(1,0), mid = s.sample(.25f,0);
    assert(local.water > 0 && local.ice > flat.ice && local.traction < flat.traction);
    assert(local.hoofMm > local.footMm && local.footMm > 0);
    assert(near(mid.traction, (local.traction+flat.traction)/2));
    return local;
}

int main() {
    Surface s;
    const float nan = std::numeric_limits<float>::quiet_NaN();
    for (float x : {120.01f, -121.f, nan, std::numeric_limits<float>::infinity()}) {
        s.stamp(x, 0, Contact::Foot);
        assert(s.sample(x,0).traction == 1);
    }
    assert(s.sample(120,0).depthMm() == 0 && s.sample(-120,0).depthMm() == 0);
    s.stamp(90,90,Contact::Hoof);
    assert(s.sample(90,90).depthMm() == 0);
    for (float edge : {-120.f,120.f}) {
        s.stamp(edge,0,Contact::Foot);
        s.stamp(0,edge,Contact::Hoof);
        assert(s.sample(edge,0).footMm == 8 && s.sample(0,edge).hoofMm == 16);
    }
    s.stamp(-.25f,.25f,Contact::Foot);
    assert(s.sample(0,0).footMm == 2 && s.sample(-.5f,.5f).footMm == 2);
    assert(near(s.sample(-.500001f,0).footMm, s.sample(-.499999f,0).footMm));
    for (int i=0; i<100000; ++i) s.stamp(0,0,Contact::Hoof);
    assert(s.sample(0,0).hoofMm == 20);
    s.advance(1,1,0);
    const auto wet = s.sample(0,0);
    assert(wet.water > s.sample(2,0).water && wet.traction < 1);
    s.advance(1,0,0);
    const auto dry = s.sample(0,0);
    assert(dry.water < wet.water && dry.depthMm() < wet.depthMm());
    s.advance(1,0,1);
    const auto frozen = s.sample(0,0);
    assert(frozen.ice > 0 && frozen.water < dry.water);
    s.advance(1,0,0);
    assert(s.sample(0,0).ice < frozen.ice && s.sample(0,0).water > frozen.water);
    for (int i=0; i<48; ++i) s.advance(1,0,0);
    const auto clear = s.sample(0,0);
    assert(clear.traction == 1 && clear.depthMm() == 0 && clear.water == 0 && clear.ice == 0);

    const auto ref = cycle(30);
    for (int hz : {60,120}) {
        const auto result = cycle(hz);
        assert(near(result.water,ref.water) && near(result.ice,ref.ice));
        assert(near(result.traction,ref.traction));
        assert(near(result.footMm,ref.footMm) && near(result.hoofMm,ref.hoofMm));
    }
}
