#pragma once

#include <Audio/StruckCapacitor.h>

#include <algorithm>
#include <cmath>

namespace omega::minipops7
{
// A coil and a capacitor knocked by a pulse: the whole of a drum here, as there are no oscillators. A hit
// adds to a ring still sounding, as it does in the circuit, so nothing is ever cut off.
class Ring
{
public:
    // timeConstant: how long the ring takes to fall to 37%.
    void prepare (double sampleRate, double hz, double timeConstant) noexcept
    {
        const double w = 6.283185307179586 * hz / sampleRate, r = std::exp (-1.0 / (timeConstant * sampleRate));
        c = (float) (r * std::cos (w));
        s = (float) (r * std::sin (w));
        pulseLength = std::max (2, (int) (std::min (0.003, 0.5 / hz) * sampleRate)); // soft enough not to click by itself
        reset();

        // The pulse is not over at once, so find the peak it gives, to make every ring reach 1.
        gain = 1.0f;
        hit (1.0f);
        float peak = 1.0e-6f;
        for (int i = pulseLength + (int) (sampleRate / hz); i > 0; --i)
            peak = std::max (peak, std::fabs (next()));
        gain = 1.0f / peak;
        reset();
    }

    void reset() noexcept { x = y = strength = 0.0f; left = 0; }

    void hit (float newStrength) noexcept
    {
        strength = newStrength;
        left = pulseLength;
    }

    float next() noexcept
    {
        float push = 0.0f;
        if (left > 0)
        {
            const float at = (float) left / (float) pulseLength;
            push = strength * gain * (1.0f - std::cos (6.2831853f * at)) / (float) pulseLength;
            --left;
        }
        else if (std::fabs (x) + std::fabs (y) < 1.0e-7f)
        {
            x = y = 0.0f;
            return 0.0f;
        }
        const float nx = c * x - s * y + push;
        y = s * x + c * y;
        x = nx;
        return y;
    }

private:
    float c = 0.0f, s = 0.0f, x = 0.0f, y = 0.0f, gain = 1.0f, strength = 0.0f;
    int pulseLength = 2, left = 0;
};

// Clicks into a ring at a steady rate: the teeth of a guiro, the rattle of a jawbone.
class Rattle
{
public:
    void prepare (double newSampleRate, double hz, double ringSeconds, double fadeSeconds) noexcept
    {
        sampleRate = newSampleRate;
        ring.prepare (sampleRate, hz, ringSeconds);
        fade.prepare (sampleRate, 0.001);
        fade.setTimeConstant (fadeSeconds);
        fades = fadeSeconds > 0.0;
        toNext = 0.0;
        held = 0;
        holding = false;
        strength = 0.0f;
    }

    // One that dies away by itself.
    void strike (float velocity) noexcept { fade.hit (velocity); toNext = 0.0; }
    // One that lasts for this many samples, and for as long as hold is on.
    void scrape (float velocity, int samples) noexcept { strength = velocity; held = samples; toNext = 0.0; }
    void hold (bool on) noexcept { holding = on; }
    void stop() noexcept { held = 0; holding = false; }

    float next (double rateHz) noexcept
    {
        const float loud = fades ? fade.next() : held > 0 || holding ? strength : 0.0f;
        held = std::max (0, held - 1);
        if (loud > 0.003f && (toNext -= 1.0) <= 0.0)
        {
            ring.hit (loud);
            toNext += std::max (1.0, sampleRate / rateHz);
        }
        return ring.next();
    }

private:
    Ring ring;
    omega::StruckCapacitor fade;
    double sampleRate = 96000.0, toNext = 0.0;
    float strength = 0.0f;
    int held = 0;
    bool fades = true, holding = false;
};
} // namespace omega::minipops7
