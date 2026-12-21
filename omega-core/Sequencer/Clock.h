#pragma once

#include <algorithm>
#include <cmath>

#include <Modulation/EdgeDetector.h>

namespace omega
{
// Clock pulses as voltages (0 or +5 V, half the period high), so a clock is just another
// signal in the patch bay. Rising edges are the clock ticks.
inline constexpr float clockHighVolts = 5.0f;

// Free-running clock at a rate in hertz (a tempo knob maps onto this).
class InternalClock
{
public:
    void prepare (double newSampleRate) noexcept { sampleRate = newSampleRate; reset(); }
    void reset() noexcept { phase = 0.0; }

    // Capped well below Nyquist so every pulse is at least a few samples long.
    void setRateHz (double hz) noexcept { rateHz = std::clamp (hz, 0.0, sampleRate * 0.25); }

    // One sample of clock; the first rising edge comes on the first sample after a reset.
    float next() noexcept
    {
        if (rateHz <= 0.0)
            return 0.0f; // a stopped clock stays low

        phase += rateHz / sampleRate;
        phase -= std::floor (phase);
        return phase < 0.5 ? clockHighVolts : 0.0f;
    }

private:
    double sampleRate = 44100.0, rateHz = 1.0, phase = 0.0;
};

// Clock locked to the host's musical position: a pulse every 1/pulsesPerQuarter of a quarter
// note. Stateless, so it follows host loops and jumps with no drift; silent while the host is stopped.
class HostClock
{
public:
    void setPulsesPerQuarter (double pulses) noexcept { pulsesPerQuarter = std::max (pulses, 0.0); }

    float at (double quarterNotePosition, bool hostPlaying) const noexcept
    {
        if (! hostPlaying)
            return 0.0f;

        const double x = quarterNotePosition * pulsesPerQuarter;
        return (x - std::floor (x)) < 0.5 ? clockHighVolts : 0.0f;
    }

private:
    double pulsesPerQuarter = 4.0;
};

// Passes every Nth clock pulse (N = 1 passes all). The output is high only while the input
// is high on a passed pulse, so the pulse width follows the input's.
class ClockDivider
{
public:
    void setDivision (int n) noexcept { division = std::max (n, 1); }
    void reset() noexcept { count = 0; passing = false; edge.reset(); }

    float process (float volts) noexcept
    {
        // Each rising edge decides whether this pulse is passed, then counts it.
        if (edge.process (volts))
        {
            passing = (count == 0);
            count = (count + 1) % division;
        }
        return (passing && edge.isHigh()) ? clockHighVolts : 0.0f;
    }

private:
    EdgeDetector edge;
    int division = 1, count = 0;
    bool passing = false;
};
} // namespace omega
