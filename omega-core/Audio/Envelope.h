#pragma once

#include <algorithm>
#include <cmath>

namespace omega
{
// A decay-only envelope (no sustain): a trigger jumps the level up over a very short ramp,
// then it falls exponentially. The decay time is how long the level takes to fall 40 dB
// (to 1% of its peak). Output is 0 up to the trigger's velocity (at most 1); the instrument
// scales it to volts. Retriggering mid-decay ramps from the current level, up or down to the new
// peak, so it never clicks.
class DecayEnvelope
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        attackStep = (float) (1.0 / (0.0003 * sampleRate)); // about 0.3 ms
        setDecaySeconds (decaySeconds);
        reset();
    }

    void reset() noexcept { level = 0.0f; peak = 0.0f; ramping = false; }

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
            level += rampStep;
            if (falling ? level <= peak : level >= peak)
            {
                level = peak;
                ramping = false;
            }
        }
        else
        {
            level *= coefficient;
            if (level < 1.0e-6f)
                level = 0.0f;
        }
        return level;
    }

    float getLevel() const noexcept { return level; }

private:
    double sampleRate = 44100.0, decaySeconds = 0.3;
    float level = 0.0f, peak = 0.0f, coefficient = 0.999f, attackStep = 0.1f, rampStep = 0.0f;
    bool ramping = false, falling = false;
};
} // namespace omega
