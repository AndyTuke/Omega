#pragma once

#include "Audio/Effects/InsertEffect.h"

namespace omega
{
// A 4:1 compressor with a soft knee, both sides turned down together. Knobs: threshold dB, attack ms, release ms, gain dB.
// The design is Giannoulis, Massberg and Reiss, "Digital dynamic range compressor design", 2012. From mu-core's
// CompressorLimiterInsert (mu 74f40827).
class Compressor : public InsertEffect
{
    static constexpr float ratio = 4.0f, knee = 6.0f;

    void allocate() override { gain.prepare (sampleRate, 0.005); }
    void clear() noexcept override { released = reduction = 0.0f; }
    void tune (const Knobs& k, bool atOnce) noexcept override
    {
        threshold = k[0];
        attack = share (k[1]);
        release = share (k[2]);
        give (gain, gainOf (k[3]), atOnce);
    }
    float share (float ms) const noexcept { return (float) std::exp (-2.2 / (std::max (0.05, (double) ms) * 0.001 * sampleRate)); }

    void run (float* left, float* right, int n) noexcept override
    {
        for (int i = 0; i < n; ++i)
        {
            const float level = std::max (std::abs (left[i]), std::abs (right[i]));
            float wanted = 0.0f; // dB down
            if (level > 1.0e-6f)
            {
                const float over = 20.0f * std::log10 (level) - threshold;
                if (over >= 0.5f * knee)
                    wanted = over * (1.0f - 1.0f / ratio);
                else if (over > -0.5f * knee)
                    wanted = (over + 0.5f * knee) * (over + 0.5f * knee) / (2.0f * knee) * (1.0f - 1.0f / ratio);
            }
            // The release first, then the attack smooths what it gives, so bass does not wobble the level at its own pitch.
            released = std::max (wanted, release * released + (1.0f - release) * wanted);
            reduction = attack * reduction + (1.0f - attack) * released;
            const float g = gainOf (-reduction) * gain.next();
            left[i] *= g;
            right[i] *= g;
        }
    }
    Smoother gain;
    float threshold = 0.0f, attack = 0.0f, release = 0.0f, released = 0.0f, reduction = 0.0f;
};
} // namespace omega
