#pragma once

#include "Audio/Effects/InsertEffect.h"

#include <vector>

namespace omega
{
// Nothing goes over the ceiling. Knobs: gain dB into it, ceiling dB, release ms. It hears each peak 1.5 ms before it plays it
// and eases the level down in that time, so the sound comes out 1.5 ms late: for a main output, not for one channel of many.
// From mu-core's CompressorLimiterInsert (mu 74f40827).
class Limiter : public InsertEffect
{
    void allocate() override
    {
        window = std::max (2, (int) std::lround (0.0015 * sampleRate));
        for (auto& side : late)
            side.assign ((size_t) window, 0.0f);
        needs.assign ((size_t) window, 1.0f);
        lows.assign ((size_t) window, 1.0f);
        gain.prepare (sampleRate, 0.005);
        ceiling.prepare (sampleRate, 0.005);
    }
    void clear() noexcept override
    {
        for (auto& side : late)
            std::fill (side.begin(), side.end(), 0.0f);
        std::fill (needs.begin(), needs.end(), 1.0f);
        std::fill (lows.begin(), lows.end(), 1.0f);
        sum = (double) window;
        lowest = 1.0f;
        lowestAge = 0;
        given = 1.0f;
        at = 0;
    }
    void tune (const Knobs& k, bool atOnce) noexcept override
    {
        give (gain, gainOf (k[0]), atOnce);
        give (ceiling, gainOf (k[1]), atOnce);
        recover = (float) (1.0 - std::exp (-2.2 / (std::max (1.0, (double) k[2]) * 0.001 * sampleRate)));
    }
    void run (float* left, float* right, int n) noexcept override
    {
        for (int i = 0; i < n; ++i)
        {
            const float g = gain.next(), c = ceiling.next();
            const float l = left[i] * g, r = right[i] * g, level = std::max (std::abs (l), std::abs (r));
            const float need = level > c ? c / level : 1.0f;

            // The lowest gain any sample of the window needs, then its mean over the window: never above what the sample coming
            // out needs, and it gets there gradually.
            needs[(size_t) at] = need;
            if (need <= lowest)
                lowest = need, lowestAge = 0;
            else if (++lowestAge >= window)
            {
                lowest = 1.0f;
                for (int back = 0; back < window; ++back) // the newest of the lowest
                    if (const float v = needs[(size_t) ((at - back + window) % window)]; v < lowest)
                        lowest = v, lowestAge = back;
                if (lowest >= 1.0f)
                    lowestAge = 0;
            }
            sum += (double) lowest - (double) lows[(size_t) at];
            lows[(size_t) at] = lowest;
            const float mean = std::min (1.0f, (float) (sum / window));
            given = std::min (mean, given + (1.0f - given) * recover);

            late[0][(size_t) at] = l;
            late[1][(size_t) at] = r;
            at = at + 1 == window ? 0 : at + 1; // now the oldest, window - 1 samples back
            left[i] = late[0][(size_t) at] * given;
            right[i] = late[1][(size_t) at] * given;
        }
    }
    std::vector<float> late[2], needs, lows;
    Smoother gain, ceiling;
    double sum = 1.0;
    float recover = 0.0f, lowest = 1.0f, given = 1.0f;
    int window = 2, at = 0, lowestAge = 0;
};
} // namespace omega
