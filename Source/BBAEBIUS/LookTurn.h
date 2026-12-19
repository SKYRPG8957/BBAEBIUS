#pragma once
#include <limits>

namespace Sand {
// View yaw in radians per sample, after blade selection has consumed its input.
// Leave angle wrapping to Game::rotateView, including fast multi-turn swipes.
inline float lookTurn(float yawDelta) {
    constexpr float gain = 1.5f;
    constexpr float limit = (std::numeric_limits<float>::max)() / gain;
    // Ignore invalid samples and values that would overflow the multiplication.
    return yawDelta >= -limit && yawDelta <= limit ? yawDelta * gain : 0.f;
}
} // namespace Sand
