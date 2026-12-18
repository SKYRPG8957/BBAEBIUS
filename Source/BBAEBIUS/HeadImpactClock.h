#pragma once
#include <cmath>

namespace Sand {

// Gameplay-only reaction to confirmed head contacts. No wall-clock time,
// HP writes, ragdoll spawning or rewards. One clock travels with each fighter.
struct HeadImpactClock {
    enum class Phase { Clear, Staggered, Pending, Collapsed, Closed };
    static constexpr double MaxDelay = 600;
    unsigned bout = 0, lastContact = 0;
    Phase phase = Phase::Clear;
    double remaining = 0;
    float stagger = 0;

    void reset(unsigned newBout) {
        *this = {};
        bout = newBout;
    }

    bool pending() const { return phase == Phase::Pending; }
    bool finished() const { return phase == Phase::Closed || phase == Phase::Collapsed; }

    // Inputs are pre-helmet force and helmet coverage in [0,1].
    // The caller chooses a delay in simulation seconds for the encounter.
    bool hit(unsigned currentBout, unsigned serial, float force, float helmet, double delay) {
        if (currentBout != bout || serial <= lastContact || finished()) return false;
        lastContact = serial;
        if (!std::isfinite(force) || !std::isfinite(helmet) || !std::isfinite(delay) ||
            force <= 0 || delay < 0) return false;

        const float protection = std::fmin(1.f, std::fmax(0.f, helmet));
        const float kick = std::fmin(1.f, force) * (1 - .45f * protection);
        stagger = std::fmin(1.f, stagger + kick);
        if (stagger >= .85f) {
            // A repeat can bring the event forward, never postpone it.
            remaining = std::fmin(pending() ? remaining : MaxDelay, delay);
            phase = Phase::Pending;
        } else if (!pending()) {
            phase = Phase::Staggered;
        }
        return true;
    }

    // True on the transition only. Stop at defeat even if a delay is still due.
    bool advance(unsigned currentBout, double seconds, bool paused, bool active) {
        if (currentBout != bout || finished()) return false;
        if (!active) {
            phase = Phase::Closed;
            stagger = 0;
            remaining = 0;
            return false;
        }
        if (paused || !std::isfinite(seconds) || seconds <= 0) return false;
        stagger = static_cast<float>(std::fmax(0.0, stagger - .5 * seconds));
        if (!pending()) {
            if (!stagger) phase = Phase::Clear;
            return false;
        }
        remaining -= seconds;
        // Absorb roundoff at the final substep of a long countdown.
        if (remaining > 1.e-8) return false;
        remaining = 0;
        stagger = 0;
        phase = Phase::Collapsed;
        return true;
    }
};

} // namespace Sand
