#pragma once

#include "Audio/Effects/InsertEffect.h"

#include <numbers>

namespace omega
{
// The level goes up and down. Knobs: rate Hz, depth %, phase 0 to 180 degrees (the right side's place behind the left: at 180
// the sound swings from side to side), shape 0 to 100 % (from a smooth wave to an on and off one, its corners kept round).
// The idea is mu-core's TremoloInsert (mu 74f40827).
class Tremolo : public InsertEffect
{
    void allocate() override { depth.prepare (sampleRate, 0.005); }
    void clear() noexcept override { phase = 0.0; }
    void tune (const Knobs& k, bool atOnce) noexcept override
    {
        pace = k[0] / sampleRate;
        give (depth, 0.01f * k[1], atOnce);
        behind = k[2] / 360.0;
        edge = 0.05f + 0.1f * k[3];
        scale = 0.5f / std::tanh (edge);
    }
    void run (float* left, float* right, int n) noexcept override
    {
        for (int i = 0; i < n; ++i)
        {
            const float d = depth.next();
            left[i] *= 1.0f - d * (0.5f - wave (phase));
            right[i] *= 1.0f - d * (0.5f - wave (phase - behind));
            phase += pace;
            phase -= std::floor (phase);
        }
    }
    float wave (double at) const noexcept { return scale * std::tanh (edge * (float) std::sin (2.0 * std::numbers::pi * at)); } // -0.5 to 0.5
    Smoother depth;
    double phase = 0.0, pace = 0.0, behind = 0.0;
    float edge = 1.0f, scale = 0.5f;
};
} // namespace omega
