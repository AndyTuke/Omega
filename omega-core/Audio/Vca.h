#pragma once

#include <algorithm>

namespace omega
{
// A voltage-controlled amplifier: scales a signal by a control voltage, 0 V silent and
// fullScaleVolts (8 V on the reference instruments) at unity. Negative control is silence.
inline float vca (float signal, float controlVolts, float fullScaleVolts = 8.0f) noexcept
{
    return signal * std::clamp (controlVolts / fullScaleVolts, 0.0f, 1.0f);
}
} // namespace omega
