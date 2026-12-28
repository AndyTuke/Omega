#pragma once

#include "Audio/DcBlocker.h"
#include "Audio/Effects/EffectFilters.h"
#include "Audio/Effects/InsertEffect.h"

namespace omega
{
// A tube-like overdrive. Knobs: drive 0 to 100 (40 dB), bias 0 to 100 % (pushes the sound off the middle of the curve, which
// makes it warmer), tone Hz, level dB. The curve runs at twice the rate. From mu-core's OverdriveInsert (mu 74f40827).
class Overdrive : public InsertEffect
{
    void allocate() override
    {
        for (auto* s : { &drive, &bias, &level })
            s->prepare (sampleRate, 0.005);
        for (auto& s : sides)
            s.dc.prepare (sampleRate);
    }
    void clear() noexcept override
    {
        for (auto& s : sides)
        {
            s.rate.clear();
            s.curve.clear();
            s.tone.clear();
            s.dc.prepare (sampleRate);
        }
    }
    void tune (const Knobs& k, bool atOnce) noexcept override
    {
        const float gain = gainOf (0.4f * k[0]);
        give (drive, gain, atOnce);
        give (bias, 0.006f * k[1], atOnce);
        give (level, gainOf (k[3]) / std::sqrt (gain), atOnce); // the square root: more drive is a little louder, not 40 dB
        for (auto& s : sides)
        {
            s.tone.tune (k[2], sampleRate);
            if (atOnce)
                s.curve.clear (bias.getTarget());
        }
    }
    void run (float* left, float* right, int n) noexcept override
    {
        for (int i = 0; i < n; ++i)
        {
            const float g = drive.next(), b = bias.next(), out = level.next(), resting = std::tanh (b);
            for (int s = 0; s < 2; ++s)
            {
                float& x = (s == 0 ? left : right)[i];
                auto& side = sides[s];
                x = side.rate.process (x, [&] (float v) { return side.curve.process (v * g + b) - resting; });
                x = side.tone.process (side.dc.process (x)) * out;
            }
        }
    }
    struct Side { DoubleRate rate; SmoothTanh curve; ToneFilter tone; DcBlocker dc; } sides[2];
    Smoother drive, bias, level;
};
} // namespace omega
