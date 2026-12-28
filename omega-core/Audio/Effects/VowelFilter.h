#pragma once

#include "Audio/Effects/EffectFilters.h"
#include "Audio/Effects/InsertEffect.h"

namespace omega
{
// Three peaks where a voice has them, so the sound says ah, eh, ee, oh, oo. Knobs: vowel 0 to 100 (through all five), size -12 to
// 12 semitones (a larger or smaller mouth), sharpness %, mix %. The vowels are Peterson and Barney's, 1952. From mu-core's
// FormantInsert (mu 74f40827).
class VowelFilter : public InsertEffect
{
    void allocate() override
    {
        for (auto* s : { &level, &mix })
            s->prepare (sampleRate, 0.005);
    }
    void clear() noexcept override
    {
        for (auto& side : peaks)
            for (auto& p : side)
                p.clear();
    }
    void tune (const Knobs& k, bool atOnce) noexcept override
    {
        static constexpr double vowels[5][3] = { { 800.0, 1150.0, 2900.0 }, { 400.0, 1600.0, 2700.0 }, { 350.0, 1700.0, 2700.0 },
                                                 { 450.0, 800.0, 2830.0 }, { 325.0, 700.0, 2530.0 } };
        give (mix, 0.01f * k[3], atOnce);
        if (! atOnce && k == now)
            return;
        now = k;
        const double place = 0.04 * std::clamp (k[0], 0.0f, 100.0f);
        const int from = std::min (3, (int) place);
        const double q = 3.0 * std::pow (40.0 / 3.0, 0.01 * k[2]);
        for (int p = 0; p < 3; ++p)
        {
            const double hz = vowels[from][p] * std::pow (vowels[from + 1][p] / vowels[from][p], place - from) * std::exp2 (k[1] / 12.0);
            for (auto& side : peaks)
                side[p].tune (hz, q, sampleRate);
        }
        give (level, (float) (4.5 * std::sqrt (q / 4.0) / std::sqrt (1.29)), atOnce); // narrow peaks let less through
    }
    void run (float* left, float* right, int n) noexcept override
    {
        for (int i = 0; i < n; ++i)
        {
            const float g = level.next(), m = mix.next();
            for (int s = 0; s < 2; ++s)
            {
                float& x = (s == 0 ? left : right)[i];
                auto& p = peaks[s];
                x += m * (g * (p[0].bandAtUnity (x) + 0.5f * p[1].bandAtUnity (x) + 0.2f * p[2].bandAtUnity (x)) - x);
            }
        }
    }
    TunableFilter peaks[2][3];
    Smoother level, mix;
    Knobs now {};
};
} // namespace omega
