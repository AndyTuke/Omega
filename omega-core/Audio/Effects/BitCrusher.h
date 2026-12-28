#pragma once

#include "Audio/Effects/EffectFilters.h"
#include "Audio/Effects/InsertEffect.h"

namespace omega
{
// Fewer bits and fewer samples, as an early sampler. Knobs: bits 1 to 16, rate Hz, tone Hz, mix %. Its aliasing is the point.
// The idea is mu-core's BitcrusherInsert (mu 74f40827).
class BitCrusher : public InsertEffect
{
    void allocate() override { mix.prepare (sampleRate, 0.005); }
    void clear() noexcept override
    {
        for (auto& t : tone)
            t.clear();
        held[0] = held[1] = 0.0f;
        phase = 1.0; // the first sample is taken at once
    }
    void tune (const Knobs& k, bool atOnce) noexcept override
    {
        steps = std::exp2 (k[0] - 1.0f);
        pace = std::min (1.0, (double) k[1] / sampleRate);
        for (auto& t : tone)
            t.tune (k[2], sampleRate);
        give (mix, 0.01f * k[3], atOnce);
    }
    void run (float* left, float* right, int n) noexcept override
    {
        for (int i = 0; i < n; ++i)
        {
            if (phase >= 1.0)
            {
                phase -= std::floor (phase);
                held[0] = std::round (left[i] * steps) / steps;
                held[1] = std::round (right[i] * steps) / steps;
            }
            phase += pace;
            const float m = mix.next();
            left[i] += m * (tone[0].process (held[0]) - left[i]);
            right[i] += m * (tone[1].process (held[1]) - right[i]);
        }
    }
    ToneFilter tone[2];
    Smoother mix;
    float held[2] {}, steps = 1.0f;
    double phase = 1.0, pace = 1.0;
};
} // namespace omega
