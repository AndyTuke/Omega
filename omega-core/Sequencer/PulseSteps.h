#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace omega
{
// Turns a clock of any rate on a SYNC jack into a sequencer's steps: one pulse a step, or 2, 24 or 48 to the quarter
// note. Where steps are closer together than pulses, the ones between are timed from the last two pulses. Audio thread.
class PulseSteps
{
public:
    void prepare (double sampleRate) noexcept
    {
        hold = std::max (1, (int) (sampleRate * 0.0005));
        gate = -hold;
        reset();
    }
    // The next pulse plays step 1.
    void reset() noexcept
    {
        pulses = emitted = 0;
        since = interval = 0;
    }

    // One sample: `pulse` is true on the sample a pulse arrives. The volts of a clean clock, one pulse a step.
    float next (bool pulse, double newStepsPerPulse, float highVolts) noexcept
    {
        if (newStepsPerPulse != stepsPerPulse)
        {
            stepsPerPulse = newStepsPerPulse;
            reset();
        }
        if (pulse)
        {
            interval = pulses > 0 ? since + 1 : 0;
            since = 0;
            ++pulses;
        }
        else
            since = std::min (since + 1, 1 << 28);

        if (pulses > 0)
        {
            const double between = interval > 0 ? std::min ((double) since / interval, 0.9999) : 0.0;
            const double place = ((double) (pulses - 1) + between) * stepsPerPulse;
            if (gate <= -hold && emitted <= (std::int64_t) std::floor (place + 1.0e-6))
            {
                ++emitted;
                gate = hold;
            }
        }
        const float volts = gate > 0 ? highVolts : 0.0f;
        gate = std::max (gate - 1, -hold);
        return volts;
    }

private:
    std::int64_t pulses = 0, emitted = 0; // pulses heard, steps given out
    double stepsPerPulse = 1.0;
    int since = 0, interval = 0, hold = 48;
    int gate = -48; // above 0: high for so long; below: low for so long
};
} // namespace omega
