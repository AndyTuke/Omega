#pragma once

#include "CornerRounder.h"

#include <algorithm>
#include <cmath>

namespace omega
{
// A decay-only envelope (no sustain): a trigger jumps the level up over a very short ramp,
// then it falls exponentially. The decay time is how long the level takes to fall 40 dB
// (to 1% of its peak). Output is 0 up to the trigger's velocity (at most 1); the instrument
// scales it to volts. Retriggering mid-decay ramps from the current level, up or down to the new
// peak, and the corners are rounded, so it does not click.
class DecayEnvelope
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        rounder.prepare (sampleRate);
        setRounded (rounded);
        setDecaySeconds (decaySeconds);
        reset();
    }

    void reset() noexcept { level = 0.0f; peak = 0.0f; ramping = false; rounder.reset(); }

    // Rounded, the ramp takes 1 ms; plain, 0.3 ms with sharp corners, for comparing by ear.
    void setRounded (bool shouldRound) noexcept
    {
        rounded = shouldRound;
        rounder.setOn (rounded);
        attackStep = (float) (1.0 / ((rounded ? 0.001 : 0.0003) * sampleRate));
    }

    void setDecaySeconds (double seconds) noexcept
    {
        decaySeconds = std::max (seconds, 0.001);
        coefficient = (float) std::exp (-4.605170185988091 / (decaySeconds * sampleRate));
    }

    void trigger (float velocity = 1.0f) noexcept
    {
        peak = std::clamp (velocity, 0.0f, 1.0f);
        ramping = true;
        falling = level > peak; // a weaker hit while the last one still rings
        rampStep = attackStep * (falling ? peak - level : peak);
    }

    float next() noexcept
    {
        if (ramping)
        {
            if (level != peak)
                level += rampStep;
            if (falling ? level <= peak : level >= peak)
            {
                level = peak;
                // Let the rounded level arrive first, or a very short decay would never reach its peak.
                ramping = std::fabs (rounder.get (level) - peak) > 0.05f * peak;
            }
        }
        else
        {
            level *= coefficient;
            if (level < 1.0e-6f)
                level = 0.0f;
        }
        return rounder.process (level);
    }

    float getLevel() const noexcept { return rounder.get (level); }

private:
    CornerRounder rounder;
    double sampleRate = 44100.0, decaySeconds = 0.3;
    float level = 0.0f, peak = 0.0f, coefficient = 0.999f, attackStep = 0.1f, rampStep = 0.0f;
    bool ramping = false, falling = false, rounded = true;
};
} // namespace omega
