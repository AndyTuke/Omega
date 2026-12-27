#pragma once

#include <Audio/StateVariableFilter.h>

#include <algorithm>
#include <array>
#include <cmath>

// The parts the analogue drum machines of about 1980 are made of, as arithmetic: volts, amperes, ohms, farads and seconds.
// The instruments put them together as on their originals' circuit diagrams (docs/rd6/design.md, docs/rd8/design.md).
namespace omega::circuit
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
        const double c = 2.0 * timeConstant * sampleRate; // trapezoidal, for the shortest of them to be right at every rate
        keep = (float) ((c - 1.0) / (c + 1.0));
        gain = (float) (share * c / (c + 1.0));
        last = out = 0.0f;
    }
    float next (float in) noexcept
    {
        out = keep * out + gain * (in - last);
        last = in;
        return out;
    }

private:
    float keep = 0.9f, gain = 1.0f, last = 0.0f, out = 0.0f;
};

// A drum: an amplifier fed back through two capacitors, with a resistor across them and another from between them to
// ground. Knocked, it rings at 1 / (2 pi sqrt (first * second * across * ground)) and dies away. A smaller ground resistor
// raises the note, and may change at any moment: what the capacitors hold carries on.
class RingingT
{
public:
    // first: the capacitor to the amplifier's input; second: the one to its output.
    void prepare (double sampleRate, double first, double second, double across, float highestVolts, float lowestVolts) noexcept
    {
        halfFirst = (float) (0.5 / (sampleRate * first));
        halfSecond = (float) (0.5 / (sampleRate * second));
        bridge = (float) (1.0 / across);
        above = highestVolts;
        below = lowestVolts;
        reset();
    }
    void prepare (double sampleRate, double capacitor, double across, float highestVolts, float lowestVolts) noexcept
    {
        prepare (sampleRate, capacitor, capacitor, across, highestVolts, lowestVolts);
    }
    void reset() noexcept { v1 = v2 = lastIn = lastPull = lastSum = 0.0f; }

    // current: what else flows in between the capacitors, in amperes; ground counts the resistors it comes through too.
    // ringOn: the output fed back there upside down through a resistor, as so many amperes a volt, which makes it ring longer.
    float next (float in, float ground, float current = 0.0f, float ringOn = 0.0f) noexcept
    {
        const float g = 1.0f / ground, p = halfFirst * bridge, r = halfSecond * (bridge - ringOn), q = halfSecond * g;
        const float a = v1 - p * lastSum, b = v2 + halfSecond * lastPull + (q + halfSecond * ringOn) * in - halfSecond * current;
        const float det = (1.0f + p) * (1.0f + r) - p * (r - q);
        v1 = (a * (1.0f + r) - p * b) / det;
        v2 = (b * (1.0f + p) - (r - q) * a) / det;
        if (std::fabs (v1) + std::fabs (v2) < 1.0e-9f)
            v1 = v2 = 0.0f;
        lastIn = in;
        lastSum = v1 + v2;
        lastPull = g * (in + v1) + ringOn * (in + lastSum) - current - bridge * lastSum;
        const float out = in + lastSum;
        // The amplifier runs out of supply, on the 606 on one side well before the other.
        return out >= 0.0f ? held (out, above) : -held (-out, below);
    }
    float middle() const noexcept { return lastIn + v1; } // volts between the capacitors

private:
    static float held (float x, float limit) noexcept
    {
        const float knee = 0.7f * limit, room = limit - knee;
        return x <= knee ? x : knee + room * std::tanh ((x - knee) / room);
    }
    float halfFirst = 0.0f, halfSecond = 0.0f, bridge = 0.0f, above = 5.0f, below = 5.0f;
    float v1 = 0.0f, v2 = 0.0f, lastIn = 0.0f, lastSum = 0.0f, lastPull = 0.0f; // lastPull: what flowed into the second capacitor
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
    // bias: the resistor that feeds the base from the 15 V supply; emitter: one under the transistor, which softens it.
    void prepare (double sampleRate, double baseCapacitor, float bias = 1.0e6f, float emitter = 0.0f) noexcept
    {
        supply = 14.4f / bias;
        soften = emitter / thermal;
        baseStep = (float) (1.0 / (sampleRate * baseCapacitor));
        perSecond = (float) sampleRate;
        base = thermal * std::log (supply / (0.205f * saturation)); // where it rests: its points empty, it carries the base current alone
        w = 1.0f;
    }
    // The sound at the base; before the points it pulls.
    void drive (float sound) noexcept
    {
        float open = saturation * std::exp (std::min (1.2f, base + sound) / thermal);
        if (soften > 0.0f)
        {
            const float l = std::log1p (open * soften); // the resistor takes its share of the volts (Lambert's W, nearly)
            open = l * (1.0f - std::log1p (l) / (2.0f + l)) / soften;
        }
        open = std::min (open, 0.02f);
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
    static constexpr float saturation = 1.0e-14f;
    float supply = 14.4e-6f, soften = 0.0f, baseStep = 10.0f, perSecond = 96000.0f, base = 0.55f, flow = 0.0f, w = 1.0f;
};

// One resistor and one capacitor, true to them up to the highest notes at any rate.
struct OnePole
{
    float step = 0.1f, held = 0.0f;
    void prepare (double sampleRate, double hz) noexcept
    {
        const double g = std::tan (3.141592653589793 * std::min (hz, 0.45 * sampleRate) / sampleRate); // above half the rate it would run away
        step = (float) (g / (1.0 + g));
        held = 0.0f;
    }
    float low (float in) noexcept
    {
        const float move = step * (in - held), out = held + move;
        held = out + move;
        return out;
    }
    float high (float in) noexcept { return in - low (in); }
};

struct Filter : StateVariableFilter
{
    void tune (double newSampleRate, double hz, double q) noexcept
    {
        prepare (newSampleRate);
        setResonance ((float) ((1.41 - 1.0 / q) / 1.39));
        setCutoff (hz);
    }
};

// The sound of the cymbal and both hi-hats: six square waves that never stop and belong to no scale, through two filters.
class Metal
{
public:
    // hz: of the six; mix: the volts of one of them that reach the filters.
    void prepare (double sampleRate, const std::array<double, 6>& hz, float mix) noexcept
    {
        level = mix;
        for (std::size_t i = 0; i < hz.size(); ++i)
        {
            step[i] = (float) (hz[i] / sampleRate);
            phase[i] = 0.137f * (float) (i + 1);
        }
        intoHigh.prepare (sampleRate, 7234.0);
        intoLow.prepare (sampleRate, 1461.0);
        highBand.tune (sampleRate, 7117.0, 6.05);
        lowBand.tune (sampleRate, 3454.0, 6.05);
        low = high = 0.0f;
    }
    void next() noexcept
    {
        float sum = 0.0f;
        for (std::size_t i = 0; i < step.size(); ++i)
        {
            const float before = phase[i], after = before + step[i];
            // The part of this sample the wave spent up, which keeps its folded-back harmonics down.
            const float up = std::max (0.0f, std::min (after, 0.5f) - before) + std::max (0.0f, after - 1.0f);
            square[i] = up / step[i];
            sum += square[i] - 0.5f;
            phase[i] = after >= 1.0f ? after - 1.0f : after;
        }
        sum *= level;
        const auto h = highBand.process (intoHigh.high (sum) * 82.0f / 22.0f), l = lowBand.process (intoLow.high (sum) * 82.0f / 33.0f);
        high = -(h.low + h.band);
        low = -(l.low + l.band);
    }
    float low = 0.0f, high = 0.0f;
    std::array<float, 6> square {}; // 0 to 1: how much of this sample each spent up

private:
    std::array<float, 6> step {}, phase {};
    float level = 0.03f;
    OnePole intoHigh, intoLow;
    Filter highBand, lowBand;
};
} // namespace omega::circuit
