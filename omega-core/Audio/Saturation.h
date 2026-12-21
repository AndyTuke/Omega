#pragma once

#include <cmath>

namespace omega
{
// A soft clipper: perfectly linear up to a knee, then bending smoothly towards a ceiling of 1.
// "Clean until the knob passes halfway, then crunchy" mixer channels use this.
inline float softClip (float x) noexcept
{
    constexpr float knee = 0.75f;
    const float magnitude = std::fabs (x);
    if (magnitude <= knee)
        return x;

    const float shaped = knee + (1.0f - knee) * std::tanh ((magnitude - knee) / (1.0f - knee));
    return x < 0.0f ? -shaped : shaped;
}
} // namespace omega
