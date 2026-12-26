#pragma once

#include <Audio/Saturation.h>

#include <algorithm>
#include <cmath>

namespace omega::minipops7
{
// A distortion pedal of the late seventies: a very high gain amplifier that is too slow for loud high notes,
// so the harder it is driven the duller it gets; two diodes that hold the result flat; then a tone filter.
class PedalDistortion
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        lowCut = coefficient (30.0);
        low = slow = lastIn = dull = 0.0f;
    }

    // drive 0 to 1, toneHz the corner of the filter after it.
    float process (float in, float drive, float toneHz) noexcept
    {
        low += lowCut * (in - low);
        const float gain = std::exp (drive * 6.2f); // 1 to 54 dB
        slow += coefficient (std::min (18000.0, 1.0e6 / (double) gain)) * ((in - low) * gain - slow);
        const float clipped = diodes (slow);
        dull += coefficient ((double) toneHz) * (clipped - dull);
        return dull;
    }

private:
    // The average of the diodes' curve between this sample and the last, which keeps its folded-back harmonics
    // down. The curve is tanh; its integral is ln cosh.
    float diodes (float x) noexcept
    {
        const auto area = [] (double v) { v = std::fabs (v); return v + std::log1p (std::exp (-2.0 * v)); };
        const double step = (double) x - (double) lastIn;
        const float out = std::fabs (step) > 1.0e-3 ? (float) ((area (x) - area (lastIn)) / step)
                                                    : std::tanh (0.5f * (x + lastIn));
        lastIn = x;
        return out;
    }

    float coefficient (double hz) const noexcept
    {
        return (float) (1.0 - std::exp (-6.283185307179586 * std::min (hz, 0.45 * sampleRate) / sampleRate));
    }

    double sampleRate = 96000.0;
    float lowCut = 0.0f, low = 0.0f, slow = 0.0f, lastIn = 0.0f, dull = 0.0f;
};
} // namespace omega::minipops7
