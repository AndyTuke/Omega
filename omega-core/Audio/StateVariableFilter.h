#pragma once

#include <algorithm>
#include <cmath>

namespace omega
{
struct SvfOutputs
{
    float low = 0.0f, band = 0.0f, high = 0.0f;
};

// A 2-pole state-variable filter (zero-delay-feedback form, stable under fast cutoff changes).
// It gives low-pass, band-pass and high-pass at once; the band-pass is scaled to peak at unity.
// Resonance does not thin the low end, unlike a ladder filter. Set the cutoff as often as you
// like (per sample is fine). Cutoff in hertz, resonance 0 to 1 (1 is close to self-oscillation).
class StateVariableFilter
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        setCutoff (cutoffHz);
        reset();
    }

    void reset() noexcept { s1 = 0.0f; s2 = 0.0f; }

    void setCutoff (double hz) noexcept
    {
        cutoffHz = std::clamp (hz, 5.0, sampleRate * 0.45);
        g = (float) std::tan (3.141592653589793 * cutoffHz / sampleRate);
        updateCoefficients();
    }

    void setResonance (float amount) noexcept
    {
        // Damping from a gentle 1.41 (no peak) down to 0.02 (rings for a long time).
        k = 1.41f - std::clamp (amount, 0.0f, 1.0f) * 1.39f;
        updateCoefficients();
    }

    // Soft saturation inside the filter, as an analogue state-variable filter overdrives in its own
    // integrators: the two states are held under `headroom` (signal units) by a tanh curve, which
    // tames the resonant peak at high levels and thickens a loud input. 0 turns it off (clean).
    void setSaturation (float headroom) noexcept { saturation = std::max (0.0f, headroom); }

    SvfOutputs process (float in) noexcept
    {
        const float v3 = in - s2;
        const float v1 = a1 * s1 + a2 * v3;
        const float v2 = s2 + a2 * s1 + a3 * v3;
        s1 = 2.0f * v1 - s1;
        s2 = 2.0f * v2 - s2;
        if (saturation > 0.0f)
        {
            s1 = saturation * std::tanh (s1 / saturation);
            s2 = saturation * std::tanh (s2 / saturation);
        }

        SvfOutputs out;
        out.low = v2;
        out.band = k * v1;
        out.high = in - k * v1 - v2;
        return out;
    }

private:
    void updateCoefficients() noexcept
    {
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    double sampleRate = 44100.0, cutoffHz = 1000.0;
    float saturation = 0.0f;
    float g = 0.1f, k = 1.41f, a1 = 0.0f, a2 = 0.0f, a3 = 0.0f, s1 = 0.0f, s2 = 0.0f;
};
} // namespace omega
