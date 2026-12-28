#pragma once

#include "Audio/Effects/EffectFilters.h"
#include "Audio/Effects/InsertEffect.h"

namespace omega
{
// Folds the sound back on itself each time it passes full scale. Knobs: drive 0 to 100 (40 dB), tone Hz, level dB, mix %.
// Averaged from sample to sample at twice the rate, against aliasing. From mu-core's FoldInsert (mu 74f40827).
class Folder : public InsertEffect
{
    void allocate() override
    {
        for (auto* s : { &drive, &level, &mix })
            s->prepare (sampleRate, 0.005);
    }
    void clear() noexcept override
    {
        for (auto& s : sides)
        {
            s.rate.clear();
            s.dryRate.clear();
            s.tone.clear();
            s.before = 0.0;
        }
    }
    void tune (const Knobs& k, bool atOnce) noexcept override
    {
        give (drive, gainOf (0.4f * k[0]), atOnce);
        give (level, gainOf (k[2]), atOnce);
        give (mix, 0.01f * k[3], atOnce);
        for (auto& s : sides)
            s.tone.tune (k[1], sampleRate);
    }
    void run (float* left, float* right, int n) noexcept override
    {
        for (int i = 0; i < n; ++i)
        {
            const float g = drive.next(), out = level.next(), m = mix.next();
            for (int s = 0; s < 2; ++s)
            {
                float& x = (s == 0 ? left : right)[i];
                auto& side = sides[s];
                const float dry = side.dryRate.process (x, [] (float v) { return v; }); // as late as the folded sound
                const float wet = side.tone.process (side.rate.process (x, [&] (float v) { return side.fold (v * g); })) * out;
                x = dry + m * (wet - dry);
            }
        }
    }
    struct Side
    {
        DoubleRate rate, dryRate;
        ToneFilter tone;
        double before = 0.0;

        // The mean of the fold (a triangle of period 4) over the step from the last sample.
        float fold (float in) noexcept
        {
            const double x = in, step = x - before;
            const double y = std::abs (step) < 1.0e-5 ? value (0.5 * (x + before)) : (area (x) - area (before)) / step;
            before = x;
            return (float) y;
        }
        static double phase (double x) noexcept
        {
            const double t = std::fmod (x + 1.0, 4.0);
            return t < 0.0 ? t + 4.0 : t;
        }
        static double value (double x) noexcept { const double t = phase (x); return t < 2.0 ? t - 1.0 : 3.0 - t; }
        static double area (double x) noexcept { const double t = phase (x); return t < 2.0 ? 0.5 * t * t - t : -0.5 * t * t + 3.0 * t - 4.0; }
    } sides[2];
    Smoother drive, level, mix;
};
} // namespace omega
