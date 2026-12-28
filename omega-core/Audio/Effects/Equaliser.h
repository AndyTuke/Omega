#pragma once

#include "Audio/Effects/EffectFilters.h"
#include "Audio/Effects/InsertEffect.h"

namespace omega
{
// Three bands: a low shelf at 200 Hz, a bell anywhere, a high shelf at 8 kHz. Knobs: low dB, middle dB, middle Hz, high dB.
// The layout is mu-core's EqInsert (mu 74f40827).
class Equaliser : public InsertEffect
{
    void clear() noexcept override
    {
        for (auto& side : bands)
            for (auto& b : side)
                b.clear();
    }
    void tune (const Knobs& k, bool atOnce) noexcept override
    {
        if (! atOnce && k == now)
            return;
        now = k;
        for (auto& side : bands)
        {
            side[0].lowShelf (200.0, 0.7, k[0], sampleRate);
            side[1].bell (k[2], 1.0, k[1], sampleRate);
            side[2].highShelf (8000.0, 0.7, k[3], sampleRate);
        }
    }
    void run (float* left, float* right, int n) noexcept override
    {
        for (int i = 0; i < n; ++i)
        {
            for (auto& b : bands[0]) left[i] = b.equalise (left[i]);
            for (auto& b : bands[1]) right[i] = b.equalise (right[i]);
        }
    }
    TunableFilter bands[2][3];
    Knobs now {};
};
} // namespace omega
