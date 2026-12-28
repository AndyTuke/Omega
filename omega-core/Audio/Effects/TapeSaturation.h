#pragma once

#include "Audio/DcBlocker.h"
#include "Audio/Effects/EffectFilters.h"
#include "Audio/Effects/InsertEffect.h"

namespace omega
{
// A tape machine driven hard. Knobs: drive 0 to 100 (24 dB), bump 0 to 100 % (the lift of the lows a playback head gives, up to
// 4 dB at 75 Hz), tone Hz, level dB. The highs are lifted into the curve and lowered after it, as tape is recorded and played,
// so loud highs dull first. The curve runs at twice the rate. From mu-core's TapeSatInsert and TapeEmphasis (mu 74f40827).
class TapeSaturation : public InsertEffect
{
    static constexpr float offset = 0.08f; // tape is not quite even: a little of the second harmonic

    void allocate() override
    {
        for (auto* s : { &drive, &level })
            s->prepare (sampleRate, 0.005);
        // A high shelf from 1.5 to 4.2 kHz, and its exact opposite.
        const double zero = std::tan (std::numbers::pi * 1500.0 / (2.0 * sampleRate)), pole = std::tan (std::numbers::pi * 4200.0 / (2.0 * sampleRate));
        const double scale = pole / zero / (pole + 1.0);
        const double b0 = scale * (zero + 1.0), b1 = scale * (zero - 1.0), a1 = (pole - 1.0) / (pole + 1.0);
        for (auto& s : sides)
        {
            s.lift = { (float) b0, (float) b1, (float) a1 };
            s.lower = { (float) (1.0 / b0), (float) (a1 / b0), (float) (b1 / b0) };
        }
    }
    void clear() noexcept override
    {
        for (auto& s : sides)
        {
            s.rate.clear();
            s.curve.clear (offset);
            s.lift.state = s.lower.state = 0.0f;
            s.bump.clear();
            s.tone.clear();
            s.dc.prepare (sampleRate);
        }
    }
    void tune (const Knobs& k, bool atOnce) noexcept override
    {
        const float gain = gainOf (0.24f * k[0]);
        give (drive, gain, atOnce);
        give (level, gainOf (k[3]) / std::sqrt (gain), atOnce);
        for (auto& s : sides)
        {
            s.bump.bell (75.0, 0.9, 0.04 * k[1], sampleRate);
            s.tone.tune (k[2], sampleRate);
        }
    }
    void run (float* left, float* right, int n) noexcept override
    {
        for (int i = 0; i < n; ++i)
        {
            const float g = drive.next(), out = level.next();
            for (int s = 0; s < 2; ++s)
            {
                float& x = (s == 0 ? left : right)[i];
                auto& side = sides[s];
                x = side.rate.process (x, [&] (float v) { return side.lower.process (side.curve.process (side.lift.process (v) * g + offset) - resting); });
                x = side.tone.process (side.dc.process (side.bump.equalise (x))) * out;
            }
        }
    }
    struct Shelf
    {
        float b0 = 1.0f, b1 = 0.0f, a1 = 0.0f, state = 0.0f;
        float process (float x) noexcept
        {
            const float y = b0 * x + state;
            state = b1 * x - a1 * y;
            return y;
        }
    };
    struct Side { DoubleRate rate; SmoothTanh curve; Shelf lift, lower; TunableFilter bump; ToneFilter tone; DcBlocker dc; } sides[2];
    Smoother drive, level;
    const float resting = std::tanh (offset);
};
} // namespace omega
