#pragma once

#include "Audio/Effects/InsertEffect.h"

namespace omega
{
// Turns the sound down while it is quieter than the threshold. Knobs: threshold dB, range dB (how far down; -80 is silence),
// attack ms, release ms. It opens at the threshold and closes 4 dB under it, 20 ms after, so a level that hovers there does
// not chatter. From mu-core's GateInsert (mu 74f40827), without its look-ahead: a channel must not lag its neighbours.
class NoiseGate : public InsertEffect
{
    void clear() noexcept override
    {
        heard = 0.0f;
        eased = gain = 1.0f; // it starts open, so a first note is whole
        open = true;
        hold = 0;
    }
    void tune (const Knobs& k, bool) noexcept override
    {
        opens = gainOf (k[0]);
        closes = gainOf (k[0] - 4.0f);
        shut = k[1] <= -79.5f ? 0.0f : gainOf (k[1]);
        rise = share (k[2]);
        fall = share (k[3]);
        forget = 1.0f - share (10.0f);
    }
    // Half the time for each of the two stages the gain goes through.
    float share (float ms) const noexcept { return (float) (1.0 - std::exp (-1.0 / std::max (1.0, 0.0005 * (double) ms * sampleRate))); }

    void run (float* left, float* right, int n) noexcept override
    {
        for (int i = 0; i < n; ++i)
        {
            heard = std::max (std::max (std::abs (left[i]), std::abs (right[i])), heard * forget);
            if (heard > opens)
            {
                open = true;
                hold = (int) (0.02 * sampleRate);
            }
            else if (heard < closes && --hold <= 0)
                open = false;
            const float wanted = open ? 1.0f : shut, step = wanted > gain ? rise : fall;
            eased += (wanted - eased) * step;
            gain += (eased - gain) * step;
            left[i] *= gain;
            right[i] *= gain;
        }
    }
    float opens = 0.0f, closes = 0.0f, shut = 0.0f, rise = 1.0f, fall = 1.0f, forget = 0.0f, heard = 0.0f, eased = 1.0f, gain = 1.0f;
    bool open = true;
    int hold = 0;
};
} // namespace omega
