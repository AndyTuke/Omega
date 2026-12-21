#pragma once

#include <algorithm>
#include <cmath>

namespace omega
{
// A wavefolder: a signal pushed past full scale is folded back on itself instead of clipped,
// which adds harmonics. Input is gain times the signal plus a DC bias; at gain 1 and no bias a
// signal inside -1 to +1 passes unchanged, so the effect is fully clean at the minimum.
// The bias makes the fold asymmetric, emphasising even or odd harmonics.
// smoothing 0 is a triangle fold (sharp corners); towards 1 it blends to a sine fold.
class Wavefolder
{
public:
    void setGain (float newGain) noexcept { gain = std::max (newGain, 0.0f); }
    void setBias (float newBias) noexcept { bias = newBias; }
    void setSmoothing (float amount) noexcept { smoothing = std::clamp (amount, 0.0f, 1.0f); }

    float process (float in) const noexcept
    {
        const float u = gain * in + bias;
        const float angle = 1.5707963267948966f * u;
        const float sine = std::sin (angle);
        const float triangle = 0.6366197723675814f * std::asin (sine); // (2/pi) asin(sin(x)) folds x
        return triangle + (sine - triangle) * smoothing;
    }

private:
    float gain = 1.0f, bias = 0.0f, smoothing = 0.0f;
};
} // namespace omega
