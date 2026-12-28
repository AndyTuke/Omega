#pragma once

#include "Audio/Effects/InsertEffect.h"

#include <numbers>

namespace omega
{
// The sound times a sine: bells and robots. Knobs: frequency Hz, mix %. From mu-core's RingModInsert (mu 74f40827).
class RingModulator : public InsertEffect
{
    void allocate() override { mix.prepare (sampleRate, 0.005); }
    void clear() noexcept override { phase = 0.0; }
    void tune (const Knobs& k, bool atOnce) noexcept override
    {
        pace = k[0] / sampleRate;
        give (mix, 0.01f * k[1], atOnce);
    }
    void run (float* left, float* right, int n) noexcept override
    {
        for (int i = 0; i < n; ++i)
        {
            const float m = mix.next(), g = 1.0f - m + m * (float) std::sin (2.0 * std::numbers::pi * phase);
            phase += pace;
            phase -= std::floor (phase);
            left[i] *= g;
            right[i] *= g;
        }
    }
    Smoother mix;
    double phase = 0.0, pace = 0.0;
};
} // namespace omega
