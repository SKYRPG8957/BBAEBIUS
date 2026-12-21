#include "../Source/BBAEBIUS/CrowdWave.h"
#include <cstdio>
#include <cstdlib>
#include <limits>

using Wave = Sand::CrowdWave;
using Reach = Wave::Reach;
constexpr Wave::Kind kinds[] = {Wave::Cheer, Wave::Boo, Wave::Flowers, Wave::Rise};

#define REQUIRE(expr) do { if (!(expr)) { \
    std::fprintf(stderr, "line %d: %s\n", __LINE__, #expr); std::exit(1); \
} } while (false)

static bool closeTo(float a, float b) { return std::abs(a - b) < 1e-5f; }

static void quiet(const Wave& w) {
    for (int s = 0; s < 22; ++s) for (int t = 0; t < 5; ++t) {
        const auto r = w.at(s, t);
        for (auto k : kinds) REQUIRE(r.level[k] == 0 && r.arrival[k] == 0);
    }
}

// Check every intervening frame for missed, early or re-fired arrivals.
// At the 30 Hz boundaries compare the continuous response across all rates.
static void propagation(Reach reach) {
    Wave waves[3];
    for (auto& w : waves) {
        quiet(w);
        for (auto k : kinds) REQUIRE(w.emit(k, 0, 0, reach));
    }
    for (int frame = 1; frame <= 150; ++frame) {
        for (int i = 0; i < 3; ++i) {
            auto& w = waves[i];
            const int steps = 1 << i;
            for (int sub = 1; sub <= steps; ++sub) {
                w.step(1.f / (30 * steps));
                for (int s = 0; s < 22; ++s) for (int t = 0; t < 5; ++t) {
                    const int d = 5 * (s <= 11 ? s : 22 - s) + 2 * t;
                    const bool covered = reach == Reach::Whole || d <= 12;
                    const bool arrives = covered && frame == 3 + d && sub == steps;
                    const auto r = w.at(s, t);
                    const auto reference = waves[0].at(s, t);
                    for (auto k : kinds) {
                        REQUIRE((r.arrival[k] > 0) == arrives);
                        REQUIRE(r.level[k] >= 0 && r.level[k] <= 1);
                        if (!covered || frame <= 3 + d) REQUIRE(r.level[k] == 0);
                        if (covered && frame == 4 + d) REQUIRE(r.level[k] > 0);
                        if (sub == steps) REQUIRE(closeTo(r.level[k], reference.level[k]));
                    }
                }
            }
        }
    }
    for (auto& w : waves) {
        quiet(w);
        REQUIRE(w.emit(Wave::Cheer, 21, 4, reach));
        w.step(8.0 / 30);
        REQUIRE(w.at(0, 4).arrival[Wave::Cheer] > 0);
        REQUIRE(w.at(0, 4).arrival == w.at(20, 4).arrival);
        REQUIRE(w.at(0, 3).arrival[Wave::Cheer] == 0);
        w.step(2.0 / 30);
        REQUIRE(w.at(0, 3).arrival[Wave::Cheer] > 0);
    }
}

static void limits() {
    Wave w;
    REQUIRE(w.emit(Wave::Cheer, 0, 0, Reach::Local));
    w.step(.59);
    REQUIRE(!w.emit(Wave::Cheer, 21, 1, Reach::Local));
    REQUIRE(w.emit(Wave::Boo, 0, 0, Reach::Local));
    w.step(.01);
    REQUIRE(w.emit(Wave::Cheer, 0, 0, Reach::Local));
    w.reset();
    quiet(w);
    for (int s = 0; s < 12; s += 2)
        REQUIRE(w.emit(Wave::Cheer, s, 0, Reach::Local));
    REQUIRE(!w.emit(Wave::Cheer, 12, 0, Reach::Local));
    w.step(8.0 / 30);
    // Two fronts reach sector 1 together. Neither sound nor effects double up.
    REQUIRE(closeTo(w.at(1, 0).arrival[Wave::Cheer], 2.f / 3));
    w.step(.2);
    REQUIRE(closeTo(w.at(1, 0).level[Wave::Cheer], 2.f / 3));
    REQUIRE(w.emit(Wave::Cheer, 0, 0, Reach::Whole));
    REQUIRE(!w.emit(Wave::Cheer, 11, 4, Reach::Whole));
    w.step(12);
    quiet(w);
    REQUIRE(w.emit(Wave::Cheer, 12, 0, Reach::Local));
    REQUIRE(w.emit(Wave::Cheer, 11, 4, Reach::Whole));
    w.reset();
    w.step(.3);
    quiet(w);

    // From the middle tier, the last two rows finish at (3 + 55 + 4)/30 + .60 s.
    REQUIRE(w.emit(Wave::Flowers, 0, 2, Reach::Whole, 2.f));
    w.step(-1);
    w.step(std::numeric_limits<double>::infinity());
    quiet(w);
    w.step(.1);
    REQUIRE(w.at(0, 2).arrival[Wave::Flowers] == 1.f);
    w.step(59.0 / 30);
    REQUIRE(w.at(11, 0).arrival[Wave::Flowers] > 0);
    REQUIRE(w.at(11, 0).arrival == w.at(11, 4).arrival);
    w.step(.59);
    REQUIRE(w.at(11, 0).level[Wave::Flowers] > 0);
    REQUIRE(!w.emit(Wave::Flowers, 0, 2, Reach::Whole));
    w.step(.01);
    quiet(w);
    REQUIRE(w.emit(Wave::Flowers, 0, 2, Reach::Whole));
}

static void weatherAndTiming() {
    Wave w;
    for (auto k : kinds) REQUIRE(w.emit(k, 4, 2, Reach::Whole, .8f));
    w.step(.2);
    const auto dry = w.at(4, 2);
    w.step(0, 1, 0);
    const auto rain = w.at(4, 2);
    w.step(0, 0, 1);
    const auto snow = w.at(4, 2);
    for (auto k : kinds) {
        REQUIRE(closeTo(dry.arrival[k], .8f) && dry.level[k] > 0);
        REQUIRE(closeTo(rain.level[k], dry.level[k] * .65f));
        REQUIRE(closeTo(snow.level[k], dry.level[k] * .5f));
        REQUIRE(rain.arrival[k] == 0 && snow.arrival[k] == 0);
    }
    REQUIRE(closeTo(dry.level[Wave::Rise], .8f));
    w.step(.1, 1, 1);
    REQUIRE(closeTo(w.at(4, 2).level[Wave::Cheer], .8f * .65f * .5f));
    REQUIRE(w.at(5, 2).arrival[Wave::Flowers] > 0);
    REQUIRE(w.at(5, 2).arrival[Wave::Flowers] < .8f * .65f * .5f);
    w.step(.4);
    REQUIRE(w.at(4, 2).level[Wave::Flowers] == 0);
    REQUIRE(w.at(4, 2).level[Wave::Boo] > 0);
}

int main() {
    Wave w;
    REQUIRE(Wave::tierForRow(0) == 0 && Wave::tierForRow(11) == 4);
    REQUIRE(Wave::tierForRow(-1) == -1 && Wave::tierForRow(12) == -1);
    REQUIRE(!w.emit(Wave::Boo, -1, 0, Reach::Whole));
    REQUIRE(!w.emit(Wave::Boo, 22, 0, Reach::Local));
    REQUIRE(!w.emit(Wave::Boo, 0, 5, Reach::Whole));
    REQUIRE(!w.emit(Wave::Boo, 0, 0, Reach::Local, std::numeric_limits<float>::quiet_NaN()));
    REQUIRE(w.at(0, -1).level[Wave::Cheer] == 0);
    propagation(Reach::Local);
    propagation(Reach::Whole);
    limits();
    weatherAndTiming();
    std::puts("CrowdWave: 22 x 5, four reactions, local/whole at 30/60/120 Hz, limits and weather OK");
}
