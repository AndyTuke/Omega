#pragma once

#include <algorithm>
#include <cmath>

namespace omega
{
// A subharmonic oscillator: a waveform at 1/N of a master oscillator's frequency that stays locked
// to it, as a digital divider on an analogue oscillator's cycle does (the Subharmonicon's SUB 1 and
// SUB 2). It counts the master's cycles; the sub's phase is (cycles counted + master phase) / N,
// so it is always an exact undertone, never drifting against the master.
// Changing N takes effect at the master's next cycle start, so the sub never jumps mid-cycle.
class SubDivider
{
public:
    void reset() noexcept { count = 0; division = pendingDivision; }
    void setDivision (int n) noexcept { pendingDivision = std::clamp (n, 1, 16); }
    int getDivision() const noexcept { return division; }

    // Where this sub is in its own cycle (0 up to 1), for the master's current phase.
    double phaseFor (double masterPhase) const noexcept { return ((double) count + masterPhase) / (double) division; }

    // Band-limited saw, -1 to +1, at the master phase and phase increment given.
    float saw (double masterPhase, double masterIncrement) const noexcept
    {
        const double t = phaseFor (masterPhase), dt = masterIncrement / (double) division;
        return (float) (2.0 * t - 1.0) - blep (t, dt);
    }

    // Band-limited pulse; width is the fraction of the cycle spent high.
    float pulse (double masterPhase, double masterIncrement, float width) const noexcept
    {
        const double t = phaseFor (masterPhase), dt = masterIncrement / (double) division;
        const double falling = t + 1.0 - (double) width;
        float out = t < (double) width ? 1.0f : -1.0f;
        out += blep (t, dt);
        out -= blep (falling - std::floor (falling), dt);
        return out;
    }

    // Call once per sample after reading the outputs, saying whether the master just wrapped.
    void advance (bool masterWrapped) noexcept
    {
        if (! masterWrapped)
            return;
        if (++count >= division)
        {
            count = 0;
            division = pendingDivision; // a new division starts on a fresh sub cycle
        }
    }

private:
    static float blep (double t, double dt) noexcept
    {
        if (dt <= 0.0)
            return 0.0f;
        if (t < dt)
        {
            t /= dt;
            return (float) (t + t - t * t - 1.0);
        }
        if (t > 1.0 - dt)
        {
            t = (t - 1.0) / dt;
            return (float) (t * t + t + t + 1.0);
        }
        return 0.0f;
    }

    int count = 0, division = 1, pendingDivision = 1;
};
} // namespace omega
