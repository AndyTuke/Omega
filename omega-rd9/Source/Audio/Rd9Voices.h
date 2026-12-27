#pragma once

#include <Audio/DrumCircuit.h>

#include <algorithm>
#include <array>
#include <cmath>

// The TR-909's analogue sound generators as arithmetic, from the values on its circuit diagram (docs/rd9/design.md); the
// recorded ones are in Rd9Metal.h. Every voice is struck with the accent line's volts, 6 for a plain hit and up to 14.
namespace omega::rd9
{
using namespace omega::circuit;

// What a hit is here: 2 ms during which the envelopes' capacitors fill from the accent line.
struct Hit
{
    float volts = 0.0f;
    int left = 0;
    void strike (float height, double sampleRate) noexcept
    {
        volts = height;
        left = (int) (0.002 * sampleRate);
    }
    bool next() noexcept // still down?
    {
        const bool down = left > 0;
        left -= down ? 1 : 0;
        return down;
    }
};

// One of those capacitors, filled through a transistor and emptied through resistors.
class Held
{
public:
    void prepare (double sampleRate, double fillSeconds) noexcept
    {
        volts = 0.0f;
        dt = (float) (1.0 / sampleRate);
        fill = (float) (1.0 - std::exp (-1.0 / (fillSeconds * sampleRate)));
    }
    void raise (float to) noexcept { volts += to > volts ? fill * (to - volts) : 0.0f; }
    void fall (float seconds, float to = 0.0f) noexcept { volts += (to - volts) * std::min (1.0f, dt / seconds); }

    float volts = 0.0f;

private:
    float dt = 1.0e-5f, fill = 0.1f;
};

// The voices' amplifier: a transistor that shunts less of the sound to ground the more current its envelope sends through the
// base resistor. 0 to 1; opening from a diode's drop, and never quite straight.
inline float gateOf (float envelope, float baseOhms) noexcept
{
    const float over = envelope - diode;
    if (over < -0.4f)
        return 0.0f;
    const float open = 0.0273f * (470.0e3f / baseOhms) * (over > 0.6f ? over : 0.04f * std::log1p (std::exp (over / 0.04f)));
    return open / (1.0f + open);
}
inline float through (float gate, float sound) noexcept { return gate * (sound - 0.13f * sound * sound); }

// An oscillator: a capacitor filled and emptied between two limits, as fast as the volts say.
class Triangle
{
public:
    void prepare (double sampleRate, double ohms, double farads, float limitVolts, float start = 0.0f) noexcept
    {
        perVolt = (float) (1.0 / (ohms * farads * sampleRate));
        limit = limitVolts;
        volts = start;
        rising = true;
    }
    float next (float up, float down) noexcept
    {
        volts += perVolt * (rising ? up : -down);
        if (volts > limit)       { volts = limit - (volts - limit) * down / up; rising = false; }
        else if (volts < -limit) { volts = -limit + (-limit - volts) * up / down; rising = true; }
        return volts;
    }
    void hold (float share) noexcept { volts -= share * volts; rising = true; } // towards nothing, to start over
    float now() const noexcept { return volts; }

private:
    float perVolt = 0.01f, limit = 5.0f, volts = 0.0f;
    bool rising = true;
};

// 10k into two diodes back to back, which rounds a triangle into nearly a sine: volts in, up to 0.6 V or so out.
class Rounder
{
public:
    float operator() (float volts) const noexcept
    {
        const float at = std::clamp ((volts + reach) * perStep, 0.0f, (float) (steps - 1) - 0.001f);
        const auto i = (std::size_t) at;
        const float part = at - (float) i;
        return table[i] + part * (table[i + 1] - table[i]);
    }

private:
    static constexpr int steps = 513;
    static constexpr float reach = 8.0f, perStep = (float) (steps - 1) / (2.0f * reach);
    static std::array<float, steps> make() noexcept
    {
        std::array<float, steps> t {};
        for (int i = 0; i < steps; ++i)
        {
            const double in = (double) i / perStep - reach;
            double low = -1.0, high = 1.0;
            for (int go = 0; go < 40; ++go)
            {
                const double v = 0.5 * (low + high);
                (v + 10.0e3 * (5.0e-9 * std::sinh (v / 0.047) + v / 47.0e3) < in ? low : high) = v;
            }
            t[(std::size_t) i] = (float) (0.5 * (low + high));
        }
        return t;
    }
    static const std::array<float, steps>& shared() noexcept
    {
        static const auto made = make();
        return made;
    }
    const std::array<float, steps>& table = shared();
};

// How far an oscillator's sound is let through while a hit is down, when the original shuts it off; softened, so that a drum
// that still sounds is not cut dead.
class Hush
{
public:
    void prepare (double sampleRate) noexcept
    {
        step = (float) (1.0 - std::exp (-1.0 / (0.00025 * sampleRate)));
        now = 1.0f;
    }
    float next (bool down) noexcept { return now += step * ((down ? 0.0f : 1.0f) - now); }

private:
    float step = 0.1f, now = 1.0f;
};

inline float audioTaper (float knob) noexcept { return knob < 0.5f ? 0.3f * knob : 0.15f + 1.7f * (knob - 0.5f); }

// One oscillator that starts over at each hit, high above its note and falling to it, and a click with a breath of noise.
class BassDrum
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        dt = (float) (1.0 / sampleRate);
        osc.prepare (sampleRate, 47.0e3, 0.033e-6, 4.32f);
        loud.prepare (sampleRate, 0.4e-3);
        click.prepare (sampleRate, 0.73e-3);
        bend.prepare (sampleRate, 0.73e-3);
        edge.prepare (sampleRate, 0.66e-3, 1.0f);
        body.tune (sampleRate, 5260.0, 3.4);
        breath.prepare (sampleRate, 522.0);
        discharge = (float) (1.0 - std::exp (-1.0 / (0.00025 * sampleRate)));
        pulseFall = (float) (1.0 - std::exp (-1.0 / (0.00015 * sampleRate)));
        pulse = 0.0f;
        hold = 0;
        hit.left = 0;
    }
    void strike (float volts) noexcept
    {
        hit.strike (volts, sampleRate);
        hold = (int) (0.060 * sampleRate);
    }

    // All but noise are knobs, 0 to 1.
    float next (float noise, float tune, float attack, float decay, float depth, float pitch) noexcept
    {
        const bool down = hit.next();
        if (down)
        {
            loud.raise (hit.volts - 0.3f);
            click.raise (hit.volts - 0.3f);
            bend.raise (13.7f); // whatever the accent
            osc.hold (discharge);
        }
        if (hold > 0)
            --hold;
        else
            loud.fall (0.33e-6f / (1.0f / (70.0e3f + 1.0e6f * audioTaper (decay)) + 1.0f / 600.0e3f));
        if (! down)
        {
            bend.fall (0.33e-6f / (1.0f / (40.0e3f + 500.0e3f * audioTaper (tune)) + 1.0f / 330.0e3f)); // 28 ms in the middle, as recorded
            click.fall (0.006f);
            const float volts = 1.34f * std::exp2 (1.4f * (pitch - 0.5f)) + depth * bend.volts;
            osc.next (volts, volts);
        }
        const float tone = through (gateOf (loud.volts, 470.0e3f), rounded (osc.now()));

        // The trigger's own pulse, which this envelope mostly lets through as it ends, when the note begins.
        pulse = down ? 1.0f : pulse - pulseFall * pulse;
        const float snap = -body.process (edge.next (pulse)).low;
        const float struck = gateOf (click.volts, 470.0e3f) * (0.28f + 0.62f * attack) * (snap + 1.6f * breath.low (noise));
        return tone + struck;
    }

private:
    Hit hit;
    Triangle osc;
    Rounder rounded;
    Held loud, click, bend;
    Coupling edge;
    Filter body;
    OnePole breath;
    double sampleRate = 96000.0;
    float dt = 1.0e-5f, discharge = 0.1f, pulse = 0.0f, pulseFall = 0.1f;
    int hold = 0;
};

// Two oscillators that never stop, bent up by each hit, and noise in two bands: a short bright one, and a lower one that
// stays as long as TONE says.
class SnareDrum
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        first.prepare (sampleRate, 47.0e3, 0.01e-6, 6.75f);
        second.prepare (sampleRate, 47.0e3, 0.0068e-6, 6.75f, 2.0f);
        bend.prepare (sampleRate, 0.47e-3);
        firstLoud.prepare (sampleRate, 0.3e-3);
        secondLoud.prepare (sampleRate, 1.1e-3);
        lowWires.prepare (sampleRate, 0.3e-3);
        highWires.prepare (sampleRate, 0.3e-3);
        hush.prepare (sampleRate);
        top.tune (sampleRate, 6000.0, 0.9);
        lowEdge.prepare (sampleRate, 1540.0);
        highEdge.tune (sampleRate, 4050.0, 1.31);
        hit.left = 0;
    }
    void strike (float volts) noexcept { hit.strike (volts, sampleRate); }
    float next (float noise, float tune, float tone, float snappy) noexcept
    {
        const bool down = hit.next();
        const float line = hit.volts - 0.3f;
        if (down)
        {
            bend.raise (14.0f);
            for (auto* h : { &firstLoud, &secondLoud, &lowWires, &highWires })
                h->raise (line);
        }
        else
        {
            bend.fall (0.0057f);
            firstLoud.fall (0.036f);
            secondLoud.fall (0.0207f);
            lowWires.fall (0.47e-6f * (100.0e3f + 500.0e3f * tone), -hit.volts / 3.0f); // emptied towards below ground, so it ends all at once
            lowWires.volts = std::max (0.0f, lowWires.volts);
            highWires.fall (0.010f);
        }
        const float volts = 1.48f * (1.0f + tune) + 0.175f * bend.volts;
        const float heard = hush.next (down);
        const float drum = heard * (through (gateOf (firstLoud.volts, 470.0e3f), rounded (first.next (volts, volts)))
                                  + 0.69f * through (gateOf (secondLoud.volts, 470.0e3f), rounded (second.next (volts, volts))));

        const float hiss = top.process (noise).low;
        const float wires = gateOf (lowWires.volts, 220.0e3f) * lowEdge.high (hiss) + 1.5f * gateOf (highWires.volts, 220.0e3f) * highEdge.process (hiss).high;
        return 1.6f * (drum + 0.45f * snappy * wires);
    }

private:
    Hit hit;
    Triangle first, second;
    Rounder rounded;
    Held bend, firstLoud, secondLoud, lowWires, highWires;
    Hush hush;
    Filter top, highEdge;
    OnePole lowEdge;
    double sampleRate = 96000.0;
};

// Three oscillators each, not in tune with each other, that fall a little unevenly, and a puff of noise.
struct TomParts { double first, second, third, loud, body, third2; }; // farads: the oscillators, then the envelopes
inline constexpr TomParts lowTomParts { 0.022e-6, 0.012e-6, 0.033e-6, 0.22e-6, 0.68e-6, 0.056e-6 };
inline constexpr TomParts midTomParts { 0.018e-6, 0.010e-6, 0.027e-6, 0.15e-6, 0.47e-6, 0.056e-6 };
inline constexpr TomParts hiTomParts  { 0.015e-6, 0.0082e-6, 0.022e-6, 0.15e-6, 0.47e-6, 0.047e-6 };

class Tom
{
public:
    void prepare (double newSampleRate, const TomParts& p) noexcept
    {
        sampleRate = newSampleRate;
        parts = p;
        dt = (float) (1.0 / sampleRate);
        const double farads[] = { p.first, p.second, p.third };
        for (std::size_t i = 0; i < osc.size(); ++i)
            osc[i].prepare (sampleRate, 47.0e3, farads[i], 6.75f, (float) i - 1.0f);
        for (auto* h : { &longBend, &shortBend, &loud, &body, &under })
            h->prepare (sampleRate, 0.4e-3);
        hard.prepare (sampleRate, 0.3e-3);
        puff.prepare (sampleRate, 0.3e-3);
        after = 0.0f;
        hush.prepare (sampleRate);
        dull.prepare (sampleRate, 1540.0);
        thin.tune (sampleRate, 722.0, 2.35);
        hit.left = 0;
    }
    void strike (float volts) noexcept { hit.strike (volts, sampleRate); }
    float next (float noise, float tune, float decay) noexcept
    {
        const bool down = hit.next();
        if (down)
        {
            longBend.raise (14.0f);
            shortBend.raise (14.0f);
            for (auto* h : { &loud, &body, &under })
                h->raise (hit.volts - 0.3f);
            hard.raise (1.0f);
            puff.raise (1.0f);
        }
        else
        {
            longBend.fall (0.220f);
            shortBend.fall (0.022f);
            loud.fall ((float) parts.loud * 470.0e3f);
            under.fall ((float) parts.third2 * 470.0e3f);
            hard.fall (0.010f);
            puff.fall (0.001f);
            const float flow = (body.volts - after) / 100.0e3f, perFarad = dt / (float) parts.body;
            body.volts -= perFarad * flow;
            after = std::max (0.0f, after + perFarad * (flow - after * (1.0f / (56.0e3f + 500.0e3f * decay) + 1.0f / 220.0e3f)));
        }
        if (down)
            after += std::min (1.0f, dt / 0.0008f) * std::max (0.0f, body.volts - after);

        const float up = 15.0f * (10.0f + 10.0f * tune) / 88.0f, fall = up + 0.045f * longBend.volts + 0.213f * shortBend.volts;
        const float heard = hush.next (down);
        const float main = rounded (osc[0].next (up, fall)), high = rounded (osc[1].next (up, fall)), low = rounded (osc[2].next (up, fall));
        const float hiss = thin.process (dull.low (noise)).high;
        const float firstGate = gateOf (loud.volts, 470.0e3f) + gateOf (after, 220.0e3f), thirdGate = gateOf (under.volts, 470.0e3f);
        return heard * (through (firstGate, main * (1.0f + 0.7f * hard.volts)) + 0.5f * through (gateOf (after, 220.0e3f), high) + through (thirdGate, low))
             + thirdGate * hiss * (0.35f + 6.0f * puff.volts);
    }

private:
    TomParts parts = lowTomParts;
    Hit hit;
    std::array<Triangle, 3> osc;
    Rounder rounded;
    Held longBend, shortBend, loud, body, under, hard, puff;
    Hush hush;
    OnePole dull;
    Filter thin;
    double sampleRate = 96000.0;
    float dt = 1.0e-5f, after = 0.0f;
};

// Three ringing filters knocked together, squashed by diodes and shut off by an envelope.
class Rim
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        rings[0].prepare (sampleRate, 0.0135e-6, 470.0e3, 13.5f, 13.5f);  // 496 Hz
        rings[1].prepare (sampleRate, 0.0357e-6, 330.0e3, 13.5f, 13.5f);  // 224 Hz
        rings[2].prepare (sampleRate, 0.0067e-6, 470.0e3, 13.5f, 13.5f);  // 1000 Hz
        trigger.prepare (sampleRate);
        edge.prepare (sampleRate, 0.05e-3, 0.03f);
        loud.prepare (sampleRate, 0.15e-3);
        thin.tune (sampleRate, 229.0, 1.58);
        hit.left = 0;
    }
    void strike (float volts) noexcept
    {
        hit.strike (volts, sampleRate);
        trigger.fire (volts);
    }
    float next() noexcept
    {
        if (hit.next())
            loud.raise (hit.volts - 0.3f);
        else
            loud.fall (0.030f);
        const float knock = std::max (0.0f, edge.next (trigger.next())); // its front only: its end would silence the highest ring
        const float all = rings[0].next (knock, 1.2e3f) / 3.6f + rings[1].next (knock, 1.2e3f) / 1.7f + rings[2].next (knock, 1.2e3f) / 2.4f;
        return 1.25f * thin.process (through (gateOf (loud.volts, 470.0e3f), rounded (1.6f * all))).high;
    }

private:
    Hit hit;
    Trigger trigger;
    Coupling edge;
    std::array<RingingT, 3> rings;
    Rounder rounded;
    Held loud;
    Filter thin;
    double sampleRate = 96000.0;
};

// Noise round 1 kHz, let through by three quick teeth and a longer one, over a darker one that fades like a room's echo.
class Hands
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        dt = (float) (1.0 / sampleRate);
        band.tune (sampleRate, 1080.0, 1.4);
        edge.prepare (sampleRate, 700.0);
        dark.prepare (sampleRate, 1200.0);
        rise = (float) (1.0 - std::exp (-1.0 / (0.00015 * sampleRate)));
        tooth = opening = room = echo = 0.0f;
        teeth = wait = 0;
    }
    void strike (float volts) noexcept
    {
        strength = volts;
        teeth = 4;
        wait = 0;
    }
    float next (float noise) noexcept
    {
        if (teeth > 0 && --wait <= 0)
        {
            tooth = strength;
            wait = (int) (0.0078 * sampleRate);
            fall = --teeth > 0 ? 0.0030f : 0.010f;
            room = std::max (room, strength);
        }
        tooth -= tooth * std::min (1.0f, dt / fall);
        opening += rise * (tooth - opening);
        room -= room * dt / 0.062f;
        echo += (room - echo) * dt / 0.004f;
        const float round = band.process (noise).band;
        return 0.73f * (edge.high (round) * opening + 0.35f * dark.low (round) * echo);
    }

private:
    Filter band;
    OnePole edge, dark;
    double sampleRate = 96000.0;
    float dt = 1.0e-5f, rise = 0.1f, tooth = 0.0f, opening = 0.0f, fall = 0.003f, room = 0.0f, echo = 0.0f, strength = 0.0f;
    int teeth = 0, wait = 0;
};
} // namespace omega::rd9
