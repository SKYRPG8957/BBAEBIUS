#pragma once
#include <limits>

namespace Sand {
// A held stroke shares the mouse with the camera. Only an uncommitted
// preselection (or a return flick) consumes the full gesture.
constexpr float chargeLook(bool selecting,bool preparing){
    return !selecting?1.f:preparing?.68f:0.f;
}
// View yaw in radians per sample.
// Leave angle wrapping to Game::rotateView, including fast multi-turn swipes.
inline float lookTurn(float yawDelta) {
    constexpr float gain = 1.5f;
    constexpr float limit = (std::numeric_limits<float>::max)() / gain;
    // Ignore invalid samples and values that would overflow the multiplication.
    return yawDelta >= -limit && yawDelta <= limit ? yawDelta * gain : 0.f;
}
} // namespace Sand
