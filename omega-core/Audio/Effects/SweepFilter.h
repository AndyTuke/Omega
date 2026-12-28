#pragma once

#include "Audio/Effects/EffectFilters.h"
#include "Audio/Effects/InsertEffect.h"

namespace omega
{
// One filter, 12 dB an octave. Knobs: frequency Hz, resonance %, kind (0 low-pass, 1 band-pass, 2 high-pass; it glides from one
// to the next).
class SweepFilter : public InsertEffect
{
    void clear() noexcept override
    {
        for (auto& s : sides)
            s.clear();
    }
    void tune (const Knobs& k, bool) noexcept override
    {
        for (auto& s : sides)
            s.tune (k[0], 0.7 * std::pow (20.0, 0.01 * k[1]), sampleRate);
        low = std::max (0.0f, 1.0f - k[2]);
        high = std::max (0.0f, k[2] - 1.0f);
        band = 1.0f - low - high;
    }
    void run (float* left, float* right, int n) noexcept override
    {
        for (int i = 0; i < n; ++i)
            for (float* x : { left + i, right + i })
            {
                const auto b = sides[x == left + i ? 0 : 1].split (*x);
                *x = low * b.low + band * b.band + high * b.high;
            }
    }
    TunableFilter sides[2];
    float low = 1.0f, band = 0.0f, high = 0.0f;
};
} // namespace omega
