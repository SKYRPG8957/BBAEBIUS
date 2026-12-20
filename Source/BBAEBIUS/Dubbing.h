#pragma once
#include <cmath>

namespace Sand::Dubbing {
// Linear gain on signed PCM, after the player's dialogue setting and fades.
// Only unusually loud syllables enter the smooth knee. Silence, timing,
// music, environmental sound and sidechain control remain unchanged.
inline constexpr float Gain=1.30f;
inline float level(float sample) noexcept {
    constexpr float knee=28000.f, headroom=4250.f;
    const float x=sample*Gain;
    const float over=std::fabs(x)-knee;
    if(over<=0.f)return x;
    return std::copysign(knee+headroom*over/(headroom+over),x);
}
}
