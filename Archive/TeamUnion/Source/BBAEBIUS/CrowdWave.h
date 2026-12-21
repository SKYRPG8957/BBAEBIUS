#pragma once
#include <array>
#include <cmath>

namespace Sand {

// One instance per arena. Pulses travel in both directions around the stands.
class CrowdWave {
public:
    static constexpr int Sectors = 22;
    static constexpr int Tiers = 5;
    enum Kind : int { Cheer, Boo, Flowers, Rise, KindCount };
    enum class Reach { Local, Whole };

    struct Response {
        std::array<float, KindCount> level{};   // Current pose / sound weights.
        std::array<float, KindCount> arrival{}; // One step only, for discrete effects.
    };

    // Gallery.inl builds twelve rows per sector, starting at the rail.
    static int tierForRow(int row) {
        return row >= 0 && row < 12 ? row * Tiers / 12 : -1;
    }

    bool emit(Kind kind, int sector, int tier, Reach reach, float strength = 1.f) {
        if (kind < Cheer || kind >= KindCount || !valid(sector, tier) ||
            !std::isfinite(strength) || strength <= 0) return false;

        // Each kind reserves slot zero for a stadium-wide event. A flurry of
        // local hits cannot crowd out the victory wave or displace a live wave.
        auto& slots = pulses[kind];
        Pulse* available = nullptr;
        if (reach == Reach::Whole) {
            if (slots[0].strength > 0) return false;
            available = &slots[0];
        } else if (reach == Reach::Local) {
            for (int i = 1; i <= LocalSlots; ++i) {
                auto& p = slots[i];
                if (p.strength == 0) available = &p;
                else if (p.age + Epsilon < RepeatDelay && distance(p, sector, tier) <= RepeatRadius)
                    return false;
            }
        }
        if (!available) return false;
        *available = {sector, tier, 0, unit(strength)};
        return true;
    }

    // Seconds of unpaused simulation time. Weather follows the current climate,
    // so a change mid-wave affects intensity without rescheduling arrivals.
    void step(double seconds, float rain = 0, float snow = 0) {
        if (!std::isfinite(seconds) || seconds < 0) seconds = 0;
        const float weather = (1.f - .35f * unit(rain)) * (1.f - .5f * unit(snow));
        responses = {};
        for (int k = 0; k < KindCount; ++k) {
            for (int slot = 0; slot <= LocalSlots; ++slot) {
                auto& p = pulses[k][slot];
                if (p.strength > 0) advance(p, k, slot == 0, seconds, weather);
            }
        }
    }

    Response at(int sector, int tier) const {
        return valid(sector, tier) ? responses[sector][tier] : Response{};
    }

    void reset() {
        pulses = {};
        responses = {};
    }

private:
    struct Pulse {
        int sector, tier;
        double age;
        float strength;
    };
    struct Shape { double attack, duration; };
    static constexpr Shape shapes[KindCount] = {
        {.20, 1.60}, {.30, 2.10}, {.20, .60}, {.10, 1.00}
    };
    static constexpr int LocalSlots = 6;
    static constexpr int LocalRadius = 12;
    static constexpr int RepeatRadius = 7;
    static constexpr double RepeatDelay = .60;
    static constexpr double Epsilon = 1e-6; // Accommodate float frame deltas at boundaries.
    std::array<std::array<Pulse, LocalSlots + 1>, KindCount> pulses{};
    std::array<std::array<Response, Tiers>, Sectors> responses{};

    static bool valid(int s, int t) {
        return s >= 0 && s < Sectors && t >= 0 && t < Tiers;
    }

    static float unit(float x) {
        return std::fmin(1.f, std::fmax(0.f, x));
    }

    // Weighted steps along the ring and up/down the stands, in 1/30 second units.
    static int distance(const Pulse& p, int s, int t) {
        const int gap = std::abs(p.sector - s);
        const int arc = gap <= Sectors / 2 ? gap : Sectors - gap;
        return 5 * arc + 2 * std::abs(p.tier - t);
    }

    static double delay(int d) { return .10 + d / 30.0; }

    static float envelope(double age, Shape shape) {
        if (age <= Epsilon) return 0;
        const double x = age < shape.attack ? age / shape.attack
            : (shape.duration - age) / (shape.duration - shape.attack);
        return static_cast<float>(x * x * (3 - 2 * x));
    }

    void advance(Pulse& p, int k, bool whole, double seconds, float weather) {
        const double previous = p.age;
        p.age += seconds;
        const int opposite = (p.sector + Sectors / 2) % Sectors;
        const int farTier = p.tier < Tiers / 2 ? Tiers - 1 : 0;
        const int radius = whole ? distance(p, opposite, farTier) : LocalRadius;
        if (p.age + Epsilon >= delay(radius) + shapes[k].duration) {
            p = {};
            return;
        }
        for (int s = 0; s < Sectors; ++s) {
            for (int t = 0; t < Tiers; ++t) {
                const int d = distance(p, s, t);
                if (d > radius) continue;
                const double start = delay(d);
                const double age = p.age - start;
                if (age < -Epsilon || age + Epsilon >= shapes[k].duration) continue;

                // Merge overlapping fronts without amplifying or replaying a single onset.
                const float gain = p.strength * weather * (1.f - d / (whole ? 140.f : 15.f));
                auto& r = responses[s][t];
                if (previous + Epsilon < start)
                    r.arrival[k] = std::fmax(r.arrival[k], gain);
                r.level[k] = std::fmax(r.level[k], gain * envelope(age, shapes[k]));
            }
        }
    }
};

} // namespace Sand
