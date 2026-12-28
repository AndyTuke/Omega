#pragma once

#include "Audio/DcBlocker.h"
#include "Audio/Effects/InsertEffect.h"

#include <numbers>

namespace omega
{
// Moves every part of the sound by the same number of Hz, so notes turn into clangs, and a few Hz give a slow endless sweep.
// Knobs: shift Hz, fine Hz, feedback %, mix %. Two chains of all-pass filters give the sound twice, a quarter turn apart
// (O. Niemitalo, "Hilbert transform with IIR all-pass filters", 2003). From mu-core's FreqShiftInsert (mu 74f40827).
class FrequencyShifter : public InsertEffect
{
    void allocate() override
    {
        for (auto* s : { &feedback, &mix })
            s->prepare (sampleRate, 0.005);
        soften = (float) (1.0 - std::exp (-2.0 * std::numbers::pi * 8000.0 / sampleRate));
    }
    void clear() noexcept override
    {
        for (auto& s : sides)
        {
            s = {};
            s.dc.prepare (sampleRate);
        }
        phase = 0.0;
    }
    void tune (const Knobs& k, bool atOnce) noexcept override
    {
        pace = (k[0] + k[1]) / sampleRate;
        give (feedback, 0.01f * std::clamp (k[2], 0.0f, 80.0f), atOnce);
        give (mix, 0.01f * k[3], atOnce);
    }
    void run (float* left, float* right, int n) noexcept override
    {
        for (int i = 0; i < n; ++i)
        {
            const float f = feedback.next(), m = mix.next();
            const double angle = 2.0 * std::numbers::pi * phase;
            const float c = (float) std::cos (angle), s = (float) std::sin (angle);
            phase += pace;
            phase -= std::floor (phase);
            left[i] += m * (sides[0].shift (left[i], f, c, s, soften) - left[i]);
            right[i] += m * (sides[1].shift (right[i], f, c, s, soften) - right[i]);
        }
    }

    struct AllPass // in steps of two samples
    {
        float x1 = 0.0f, x2 = 0.0f, y1 = 0.0f, y2 = 0.0f;
        float process (float x, float a) noexcept
        {
            const float y = a * a * (x + y2) - x2;
            x2 = x1, x1 = x;
            y2 = y1, y1 = y;
            return y;
        }
    };
    struct Side
    {
        AllPass real[4], turned[4];
        float late = 0.0f, back = 0.0f;
        DcBlocker dc;
        float shift (float x, float feedback, float c, float s, float soften) noexcept
        {
            static constexpr float forReal[] = { 0.4021921162f, 0.8561710882f, 0.9722909546f, 0.9952884791f };
            static constexpr float forTurned[] = { 0.6923878f, 0.9360654323f, 0.9882295227f, 0.9987488453f };
            // Below 90 Hz or so the two are not a quarter turn apart; nothing steady goes round.
            float a = dc.process (std::clamp (x + feedback * back, -1.0e4f, 1.0e4f)), b = a;
            for (int k = 0; k < 4; ++k)
            {
                a = real[k].process (a, forReal[k]);
                b = turned[k].process (b, forTurned[k]);
            }
            const float wet = a * c - late * s;
            late = b;
            back += soften * (wet - back);
            return wet;
        }
    } sides[2];
    Smoother feedback, mix;
    float soften = 1.0f;
    double phase = 0.0, pace = 0.0;
};
} // namespace omega
