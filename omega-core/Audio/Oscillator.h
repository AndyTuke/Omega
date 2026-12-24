#pragma once

#include <algorithm>
#include <cmath>

namespace omega
{
enum class Waveform { sine, triangle, saw, pulse };

// A phase-accumulator oscillator. One block for every instrument: pick the waveform per sample,
// shift the phase for phase or thru-zero FM, reset the phase for hard sync. Saw and pulse are
// band-limited with PolyBLEP; sine and triangle are naive (their harmonics fall away fast).
// Output is -1 to +1. Nothing here allocates, so every call is safe on the audio thread.
class Oscillator
{
public:
    void prepare (double newSampleRate) noexcept { sampleRate = newSampleRate; reset(); }
    void reset() noexcept { phase = 0.0; }

    // Capped at half the sample rate; negative frequencies are treated as zero.
    void setFrequency (double hz) noexcept { increment = std::clamp (hz / sampleRate, 0.0, 0.5); }

    // Pulse width as the fraction of the cycle spent high (0.5 is a square).
    void setPulseWidth (float width) noexcept { pulseWidth = std::clamp (width, 0.02f, 0.98f); }

    // Hard sync: restart the cycle (a master oscillator's wrap calls this on the slave).
    void syncReset() noexcept { phase = 0.0; }

    // Phase in cycles, 0 up to 1. A master reads this to know when it wrapped.
    double getPhase() const noexcept { return phase; }

    // One sample. phaseModulation (in cycles) shifts the phase for this sample only: phase
    // modulation keeps the oscillator's pitch centre fixed, which is what thru-zero FM does.
    float next (Waveform waveform, float phaseModulation = 0.0f) noexcept
    {
        double t = phase + (double) phaseModulation;
        t -= std::floor (t);
        const float out = shape (waveform, t);

        phase += increment;
        phase -= std::floor (phase);
        return out;
    }

    // What next() would give for this waveform, without moving on: for crossfading two shapes.
    float peek (Waveform waveform, float phaseModulation = 0.0f) const noexcept
    {
        const double t = phase + (double) phaseModulation;
        return shape (waveform, t - std::floor (t));
    }

    // One sample part way between two shapes: 0 is all `from`, 1 all `to`.
    float nextBlend (Waveform from, Waveform to, float amount, float phaseModulation = 0.0f) noexcept
    {
        if (amount <= 0.0f)
            return next (from, phaseModulation);
        const float a = amount < 1.0f ? peek (from, phaseModulation) : 0.0f;
        const float b = next (to, phaseModulation);
        return amount < 1.0f ? a + (b - a) * amount : b;
    }

private:
    // The residual that smooths a step discontinuity, applied in the one sample either side of it.
    static float polyBlep (double t, double dt) noexcept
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

    float shape (Waveform waveform, double t) const noexcept
    {
        switch (waveform)
        {
            case Waveform::sine:
                return (float) std::sin (6.283185307179586 * t);
            case Waveform::triangle:
                return (float) (1.0 - 4.0 * std::fabs (t - 0.5));
            case Waveform::saw:
                return (float) (2.0 * t - 1.0) - polyBlep (t, increment);
            case Waveform::pulse:
            {
                const double falling = t + 1.0 - (double) pulseWidth;
                float out = t < (double) pulseWidth ? 1.0f : -1.0f;
                out += polyBlep (t, increment);
                out -= polyBlep (falling - std::floor (falling), increment);
                return out;
            }
        }
        return 0.0f;
    }

    double sampleRate = 44100.0, phase = 0.0, increment = 0.0;
    float pulseWidth = 0.5f;
};
} // namespace omega
