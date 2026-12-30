#pragma once

#include "CornerRounder.h"

#include <algorithm>
#include <cmath>

namespace omega
{
// The classic four-knob envelope, 0 to 1, as the synthesizer chips of 1980 made it: it charges towards a point above full and
// turns there, falls to SUSTAIN while the gate lasts and to nothing after it, both ever more slowly. Decay and release times
// are how long a fall of 40 dB takes. A gate that comes back, or a new trigger, goes on from where the level is, and the
// corners are rounded, so that no note clicks over another.
class AdsrEnvelope
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        rounder.prepare (sampleRate);
        rounder.setOn (true);
        reset();
    }
    void reset() noexcept { level = 0.0f; gate = attacking = false; rounder.reset(); }
    void setTimes (double attack, double decay, double release) noexcept
    {
        attackShare = (float) (1.0 - std::exp (-std::log (overshoot / (overshoot - 1.0)) / (std::max (attack, 0.0003) * sampleRate)));
        decayShare = share (decay);
        releaseShare = share (release);
    }
    void setSustain (float s) noexcept { sustain = std::clamp (s, 0.0f, 1.0f); }
    void trigger() noexcept { attacking = true; }
    void setGate (bool on) noexcept
    {
        if (on && ! gate)
            trigger();
        gate = on;
    }
    float get() const noexcept { return level; }
    float next() noexcept
    {
        if (! gate)
            attacking = false;
        if (attacking)
        {
            level += attackShare * ((float) overshoot - level);
            if (level >= 1.0f)
            {
                level = 1.0f;
                attacking = rounder.get (level) < 0.95f; // let the rounded level arrive first, or a short decay never reaches the top
            }
        }
        else
            level += (gate ? decayShare : releaseShare) * ((gate ? sustain : 0.0f) - level);
        if (level < 1.0e-6f)
            level = 0.0f;
        return rounder.process (level);
    }

private:
    static constexpr double overshoot = 1.3;
    float share (double seconds) const noexcept { return (float) (1.0 - std::exp (-4.605170185988091 / (std::max (seconds, 0.001) * sampleRate))); }
    CornerRounder rounder;
    double sampleRate = 96000.0;
    float level = 0.0f, sustain = 0.5f, attackShare = 0.1f, decayShare = 0.01f, releaseShare = 0.01f;
    bool gate = false, attacking = false;
};
} // namespace omega
