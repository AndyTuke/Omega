#pragma once

#include <algorithm>
#include <cmath>

// The original's circuits as arithmetic, from the values on its diagram (docs/rd6/design.md).
// Volts, amperes, ohms, farads and seconds throughout.
namespace omega::rd6
{
constexpr float thermal = 0.026f, diode = 0.6f, trickle = 0.5f; // volts: a diode's drop, and with next to no current through it

// What a hit sends down a voice's trigger line: a pulse of a millisecond, as high as the hit is hard.
class Trigger
{
public:
    void prepare (double newSampleRate) noexcept
    {
        length = (int) (0.001 * newSampleRate);
        corner = (float) (1.0 - std::exp (-1.0 / (0.00002 * newSampleRate)));
        left = 0;
        height = now = 0.0f;
    }
    void fire (float volts) noexcept
    {
        height = volts;
        left = length;
    }
    float next() noexcept
    {
        const float target = left > 0 ? height : 0.0f;
        left = std::max (0, left - 1);
        return now += corner * (target - now);
    }
    float volts() const noexcept { return left > 0 ? height : 0.0f; } // for what charges at once

private:
    int length = 96, left = 0;
    float corner = 1.0f, height = 0.0f, now = 0.0f;
};

// The small capacitor each trigger goes through: what passes is its edges.
class Coupling
{
public:
    void prepare (double sampleRate, double timeConstant, float share) noexcept
    {
        keep = (float) std::exp (-1.0 / (timeConstant * sampleRate));
        gain = share;
        last = out = 0.0f;
    }
    float next (float in) noexcept
    {
        out = keep * (out + gain * (in - last));
        last = in;
        return out;
    }

private:
    float keep = 0.9f, gain = 1.0f, last = 0.0f, out = 0.0f;
};

// A drum: an amplifier fed back through two capacitors, with a resistor across them and another from between them to
// ground. Knocked, it rings at 1 / (2 pi C sqrt (across ground)) and dies away in across * C. A smaller ground resistor
// raises the note, and may change at any moment: what the capacitors hold carries on.
class RingingT
{
public:
    void prepare (double sampleRate, double capacitor, double across, float highestVolts, float lowestVolts) noexcept
    {
        half = (float) (0.5 / (sampleRate * capacitor));
        p = half / (float) across;
        above = highestVolts;
        below = lowestVolts;
        reset();
    }
    void reset() noexcept { v1 = v2 = lastIn = lastQ = 0.0f; }

    float next (float in, float ground) noexcept
    {
        const float q = half / ground, sum = v1 + v2;
        const float a = v1 - p * sum, b = v2 - p * sum + lastQ * (lastIn + v1) + q * in;
        const float det = (1.0f + p) * (1.0f + p) - p * (p - q);
        v1 = (a * (1.0f + p) - p * b) / det;
        v2 = (b * (1.0f + p) - (p - q) * a) / det;
        lastIn = in;
        lastQ = q;
        if (std::fabs (v1) + std::fabs (v2) < 1.0e-9f)
            v1 = v2 = 0.0f;
        const float out = in + v1 + v2;
        // The amplifier runs out of supply, on one side well before the other.
        return out >= 0.0f ? held (out, above) : -held (-out, below);
    }

private:
    static float held (float x, float limit) noexcept
    {
        const float knee = 0.7f * limit, room = limit - knee;
        return x <= knee ? x : knee + room * std::tanh ((x - knee) / room);
    }
    float half = 0.0f, p = 0.0f, above = 5.0f, below = 5.0f, v1 = 0.0f, v2 = 0.0f, lastIn = 0.0f, lastQ = 0.0f;
};

// The transistor that bends a drum's note: driven from a voltage through a resistor it lies across part of the ground
// resistor, and lets go little by little as the voltage falls.
inline float groundWith (float fixed, float bent, float volts, float drive) noexcept
{
    constexpr float corner = 0.04f, begins = 0.58f, conduction = 6.0f / thermal;
    const float over = (volts - begins) / corner;
    if (over < -7.0f)
        return fixed + bent;
    const float base = corner / drive * std::log1p (std::exp (over));
    return fixed + bent / (1.0f + bent * conduction * base);
}

// A capacitor a hit charges through a small resistor, to a diode's drop and a little below the trigger, and never pulls down.
struct Charge
{
    float volts = 0.0f, step = 0.1f;
    void prepare (double sampleRate, double timeConstant) noexcept
    {
        step = (float) (1.0 - std::exp (-1.0 / (timeConstant * sampleRate)));
        volts = 0.0f;
    }
    void fill (float trigger) noexcept
    {
        if (const float target = trigger - 0.1f - diode; target > volts)
            volts += step * (target - volts);
    }
};

// The original has no amplifier that opens and closes. An envelope feeds a point through a resistor, and one transistor
// keeps pulling that point to ground, letting go only on the dips of the noise or the metal at its base. So what comes out
// is not that sound made louder and softer but its dips, cut out and as high as the envelope: the grain of these machines.
class Chopper
{
public:
    void prepare (double sampleRate, double baseCapacitor) noexcept
    {
        baseStep = (float) (1.0 / (sampleRate * baseCapacitor));
        perSecond = (float) sampleRate;
        base = 0.55f;
        w = 1.0f;
    }
    // The sound at the base; before the points it pulls.
    void drive (float sound) noexcept
    {
        const float open = std::min (saturation * std::exp ((base + sound) / thermal), 0.02f);
        flow = open;
        // Its own base current, which a big resistor supplies, keeps it hanging just over its threshold.
        const float current = open * (1.0f / 200.0f + w / 5.0f);
        base += baseStep * (supply - current) / (1.0f + baseStep * current / thermal);
        w = 1.0f;
    }
    // One point: fed with `volts` through `resistor`, with `capacitor` on it.
    float pull (float& point, float volts, float resistor, float capacitor) noexcept
    {
        // Exactly where it gets to in a sample, so that the sound is as bright at every rate.
        const float feed = 1.0f / resistor, all = feed + flow / (point + thermal), settled = feed * std::max (0.0f, volts) / all;
        point = settled + (point - settled) * std::exp (-all / (capacitor * perSecond));
        w = std::min (w, std::exp (-point / thermal));
        return point;
    }

private:
    static constexpr float supply = 14.4e-6f, saturation = 1.0e-14f;
    float baseStep = 10.0f, perSecond = 96000.0f, base = 0.55f, flow = 0.0f, w = 1.0f;
};

// ---- The mixer: each level knob is a 50k potentiometer between its sources and a resistor into the summing amplifier.
// sources: what feeds the knob, as one conductance (1 / ohms); into: the resistor after it.
inline float mixerGain (float knob, float sources, float into) noexcept
{
    constexpr float track = 50.0e3f, feedback = 47.0e3f;
    const float low = std::max (1.0f, knob * track), loaded = low * into / (low + into), whole = (1.0f - knob) * track + loaded;
    return knob <= 0.0f ? 0.0f : loaded / whole / (sources + 1.0f / whole) * feedback / into; // volts out for each ampere in
}
} // namespace omega::rd6
