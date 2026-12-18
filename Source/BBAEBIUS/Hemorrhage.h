#pragma once
#include <cmath>

namespace Sand {

// Per fighter, reset with the round. Rates are game points per second.
// Fighter::bleed remains the independent input to the existing effects.
struct Hemorrhage {
    float deep = 0;
    float shallow = 0;
    float secondsLeft = 0;
    float recordedBleed = 0;
};

inline Hemorrhage afterSlash(Hemorrhage state, float depth, float bleed) {
    if (depth <= .56f || bleed <= 0) return state;
    const float limit = std::fmin(11.f, bleed);
    state.recordedBleed = limit;
    constexpr float increment = .65f; // CP01 slash, including hits at the cap
    if (depth > .70f) {
        state.deep = std::fmin(limit, state.deep + increment);
    } else {
        // Only the remaining contribution carries over to the new fade.
        state.shallow += increment;
        state.secondsLeft = 8.f;
    }
    state.shallow = std::fmin(state.shallow, limit - state.deep);
    return state;
}

struct HemorrhageStep {
    Hemorrhage next;
    float hpLoss;
    float warmthLoss;
};

inline HemorrhageStep advanceHemorrhage(Hemorrhage state, float bleed, float dt,
                                       bool limbLost) {
    if (!(dt > 0)) return {state, 0, 0};
    if (!(bleed > 0)) return {};
    const float rate = std::fmin(11.f, bleed);
    // Legacy state and scripted encounters can assign bleed without a slash.
    // A fully faded cut still remembers its visual rate and stays harmless.
    if (rate != state.recordedBleed) state = {rate, 0, 0, rate};
    float loss = rate * dt;
    if (!limbLost) {
        // Integrate a linear fade exactly, including a step across its end.
        const float elapsed = std::fmin(dt, state.secondsLeft);
        const float start = state.shallow;
        if (state.secondsLeft > 0) {
            state.shallow *= 1 - elapsed / state.secondsLeft;
            state.secondsLeft -= elapsed;
        }
        constexpr float shallowScale = .5f;
        loss = state.deep * dt + shallowScale * .5f * (start + state.shallow) * elapsed;
        loss = std::fmin(loss, rate * dt);
    }
    return {state, loss, loss * .92f};
}

} // namespace Sand
