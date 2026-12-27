#pragma once

#include "Audio/Rd6Circuit.h"

#include <Audio/Clap.h>
#include <Audio/Noise.h>
#include <Audio/StateVariableFilter.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace omega::rd6
{
// One resistor and one capacitor, true to them up to the highest notes at any rate.
struct OnePole
{
    float step = 0.1f, held = 0.0f;
    void prepare (double sampleRate, double hz) noexcept
    {
        const double g = std::tan (3.141592653589793 * hz / sampleRate);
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

// Two ringing filters knocked together: the drum, and the snap at the front of it.
class BassDrum
{
public:
    void prepare (double sampleRate) noexcept
    {
        trigger.prepare (sampleRate);
        coupling.prepare (sampleRate, 7.5e-3, 0.94f / 11.0f);
        body.prepare (sampleRate, 0.056e-6, 680.0e3, 4.6f, 8.9f); // 60 Hz, 38 ms
        snap.prepare (sampleRate, 0.015e-6, 560.0e3, 4.6f, 8.9f); // 129 Hz, 8.4 ms
    }
    void hit (float volts) noexcept { trigger.fire (volts); }
    float next() noexcept // amperes
    {
        const float knock = coupling.next (trigger.next());
        return body.next (knock, 3.3e3f) / 10.0e3f + snap.next (knock, 12.0e3f) / 18.0e3f;
    }
    static constexpr float sources = 1.0f / 10.0e3f + 1.0f / 18.0e3f, into = 47.0e3f;

private:
    Trigger trigger;
    Coupling coupling;
    RingingT body, snap;
};

// A drum whose note falls from about 300 Hz to 205 as it is struck, and the wires.
class SnareDrum
{
public:
    void prepare (double newSampleRate) noexcept
    {
        dt = (float) (1.0 / newSampleRate);
        trigger.prepare (newSampleRate);
        coupling.prepare (newSampleRate, 52.0e-6, 0.94f / 11.0f);
        drum.prepare (newSampleRate, 0.027e-6, 820.0e3, 9.3f, 4.2f);
        wires.prepare (newSampleRate, 0.47e-3);
        chopper.prepare (newSampleRate, 0.047e-6);
        filter.tune (newSampleRate, 2666.0, 0.75);
        couplingOut.prepare (newSampleRate, 800.0);
        bend = smooth = point = 0.0f;
    }
    void hit (float volts) noexcept { trigger.fire (volts); }
    float next (float noise) noexcept
    {
        const float up = trigger.volts();
        if (up > bend + 0.7f)
            bend += dt * std::min ((15.0f - bend) / 18.0e3f, (up - 0.7f - bend) / 500.0f) / 0.47e-6f;
        bend -= dt * (bend > 0.95f ? (bend - 0.6f) / 27.0e3f : bend / 74.0e3f) / 0.47e-6f;
        const float ring = drum.next (coupling.next (trigger.next()), groundWith (330.0f, 680.0f, bend * 0.635f, 17.0e3f));

        wires.fill (up);
        chopper.drive (noise);
        if (wires.volts < 1.0e-4f && point < 1.0e-4f)
            wires.volts = smooth = point = 0.0f;
        wires.volts -= dt * (wires.volts - smooth) / 27.0e3f / 0.47e-6f;
        smooth += dt * ((wires.volts - smooth) / 27.0e3f - std::max (0.0f, smooth - trickle - point) / 15.0e3f) / 0.056e-6f;
        const float hiss = couplingOut.high (filter.process (chopper.pull (point, smooth - trickle, 15.0e3f, 4.0e-9f)).high);
        return ring / 68.0e3f + hiss / 10.0e3f;
    }
    static constexpr float sources = 1.0f / 68.0e3f + 1.0f / 10.0e3f, into = 10.0e3f;

private:
    Trigger trigger;
    Coupling coupling;
    RingingT drum;
    Charge wires;
    Chopper chopper;
    Filter filter;
    OnePole couplingOut;
    float dt = 1.0e-5f, bend = 0.0f, smooth = 0.0f, point = 0.0f;
};

// Two drums that share what bends their notes, and a rumble under both. The low one falls from 175 Hz to 132; the high
// one's transistor never quite opens, so it stays at 206.
class Toms
{
public:
    void prepare (double newSampleRate) noexcept
    {
        dt = (float) (1.0 / newSampleRate);
        for (auto* t : { &lowTrigger, &highTrigger })
            t->prepare (newSampleRate);
        lowCoupling.prepare (newSampleRate, 74.7e-6, 0.94f / 11.0f);
        highCoupling.prepare (newSampleRate, 62.0e-6, 0.94f / 11.0f);
        low.prepare (newSampleRate, 0.027e-6, 2.0e6, 4.6f, 8.9f);
        high.prepare (newSampleRate, 0.018e-6, 2.0e6, 4.6f, 8.9f);
        rumble.prepare (newSampleRate, 0.15e-3);
        dark.tune (newSampleRate, 273.0, 0.74);
        soft.prepare (newSampleRate, 2300.0);
        bend = 0.0f;
        fill = (float) (1.0 - std::exp (-1.0 / (47.0e-6 * newSampleRate)));
    }
    void hitLow (float volts) noexcept { lowTrigger.fire (volts); }
    void hitHigh (float volts) noexcept { highTrigger.fire (volts); }

    struct Both { float low, high; };
    Both next (float noise) noexcept
    {
        const float up = std::max (lowTrigger.volts(), highTrigger.volts());
        bend += up > 0.7f ? fill * (15.0f - bend) : -dt * bend / 350.0e3f / 0.47e-6f;
        if (bend < 1.0e-6f)
            bend = 0.0f;
        const float l = low.next (lowCoupling.next (lowTrigger.next()), groundWith (180.0f, 820.0f, bend * 39.0f / 719.0f, 37.0e3f));
        const float h = high.next (highCoupling.next (highTrigger.next()), groundWith (100.0f, 820.0f, bend * 22.0f / 702.0f, 21.3e3f));

        if (lowTrigger.volts() > 0.0f)       share = 1.0f;
        else if (highTrigger.volts() > 0.0f) share = 0.0f;
        rumble.fill (up);
        const float open = rumble.volts - trickle;
        const float below = dark.process (noise).low * 0.32f;
        rumble.volts -= dt * rumble.volts / 1.03e6f / 0.068e-6f;
        const float under = open > 0.0f ? soft.low (below * 720.0e3f / (33.0e3f + 26.8e3f / open)) * 0.69f / 100.0e3f : 0.0f;
        return { l / 15.0e3f + share * under, h / 15.0e3f + (1.0f - share) * under };
    }
    static constexpr float sources = 2.0f / 15.0e3f + 1.0f / 100.0e3f, into = 22.0e3f;

private:
    Trigger lowTrigger, highTrigger;
    Coupling lowCoupling, highCoupling;
    RingingT low, high;
    Charge rumble;
    Filter dark;
    OnePole soft;
    float dt = 1.0e-5f, bend = 0.0f, fill = 0.1f, share = 1.0f;
};

// The sound of the cymbal and both hi-hats: six square waves that never stop and belong to no scale, through two filters.
class Metal
{
public:
    void prepare (double sampleRate) noexcept
    {
        constexpr std::array<double, 6> hz { 245.0, 306.0, 365.0, 415.0, 437.0, 619.0 };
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
            sum += up / step[i] - 0.5f;
            phase[i] = after >= 1.0f ? after - 1.0f : after;
        }
        sum *= 5.0f / 156.0f; // through 150k each into 1k
        const auto h = highBand.process (intoHigh.high (sum) * 82.0f / 22.0f), l = lowBand.process (intoLow.high (sum) * 82.0f / 33.0f);
        high = -(h.low + h.band);
        low = -(l.low + l.band);
    }
    float low = 0.0f, high = 0.0f;

private:
    std::array<float, 6> step {}, phase {};
    OnePole intoHigh, intoLow;
    Filter highBand, lowBand;
};

// Two layers: the low band swells and stays, the high one bursts and then rests on the same slow envelope.
class Cymbal
{
public:
    void prepare (double newSampleRate) noexcept
    {
        dt = (float) (1.0 / newSampleRate);
        trigger.prepare (newSampleRate);
        slow.prepare (newSampleRate, 0.22e-3);
        burst.prepare (newSampleRate, 0.22e-3);
        lowChopper.prepare (newSampleRate, 0.047e-6);
        highChopper.prepare (newSampleRate, 1.0e-6);
        lowFilter.tune (newSampleRate, 2181.0, 0.75);
        highFilter.tune (newSampleRate, 10200.0, 1.43);
        dull.prepare (newSampleRate, 3200.0);
        thin.prepare (newSampleRate, 230.0);
        second = swell = lowPoint = highPoint = 0.0f;
    }
    void hit (float volts) noexcept { trigger.fire (volts); }
    float next (const Metal& metal) noexcept
    {
        const float up = trigger.volts();
        trigger.next();
        slow.fill (up);
        burst.fill (up);
        slow.volts -= dt * slow.volts / 1.33e6f / 1.0e-6f;
        const float after = std::max (0.0f, slow.volts - trickle);
        swell += dt * ((after - swell) / 33.0e3f - std::max (0.0f, swell - trickle - lowPoint) / 33.0e3f) / 2.2e-6f;
        const float fast = 1.0f / 22.0e3f, lasting = 1.0f / 40.5e3f;
        burst.volts -= dt * (std::max (0.0f, burst.volts - trickle - highPoint) * fast + (burst.volts - second) / 68.0e3f) / 1.0e-6f;
        second += dt * (burst.volts - second) / 68.0e3f / 2.2e-6f;

        lowChopper.drive (metal.low);
        highChopper.drive (metal.high);
        const float l = lowChopper.pull (lowPoint, swell - trickle, 33.0e3f, 4.4e-9f);
        const float h = highChopper.pull (highPoint, (burst.volts * fast + 0.5f * after * lasting) / (fast + lasting) - trickle, 1.0f / (fast + lasting), 2.9e-9f);
        return thin.high (dull.low (lowFilter.process (l).high)) / 69.0e3f + 2.0f * highFilter.process (h).high / 5.6e3f;
    }
    static constexpr float sources = 1.0f / 69.0e3f + 1.0f / 5.6e3f, into = 10.0e3f;

private:
    Trigger trigger;
    Charge slow, burst;
    Chopper lowChopper, highChopper;
    Filter lowFilter, highFilter;
    OnePole dull, thin;
    float dt = 1.0e-5f, second = 0.0f, swell = 0.0f, lowPoint = 0.0f, highPoint = 0.0f;
};

// Both hi-hats, on one transistor. The open one is let ring for half a beat, then shut by a capacitor the tempo's clock
// fills, so it is longer at slow tempos; a closed hit shuts it too.
class Hats
{
public:
    void prepare (double newSampleRate) noexcept
    {
        dt = (float) (1.0 / newSampleRate);
        closedTrigger.prepare (newSampleRate);
        openTrigger.prepare (newSampleRate);
        closed.prepare (newSampleRate, 0.1e-3);
        open.prepare (newSampleRate, 0.22e-3);
        chopper.prepare (newSampleRate, 1.0e-6);
        thin.prepare (newSampleRate, 6030.0);
        filter.tune (newSampleRate, 8495.0, 1.135);
        side = openPoint = closedPoint = 0.0f;
        since = 0;
    }
    void hitClosed (float volts) noexcept { closedTrigger.fire (volts); }
    void hitOpen (float volts) noexcept
    {
        openTrigger.fire (volts);
        since = 0;
    }

    struct Both { float open, closed; };
    Both next (const Metal& metal, float halfBeatSamples) noexcept
    {
        const float up = closedTrigger.volts(), upOpen = openTrigger.volts();
        closedTrigger.next();
        openTrigger.next();
        closed.fill (up);
        open.fill (upOpen);
        since = std::min (since + 1, 1 << 28);

        closed.volts -= dt * (std::max (0.0f, closed.volts - trickle - closedPoint) / 33.0e3f + std::max (0.0f, closed.volts - trickle) / 330.0e3f) / 0.47e-6f;
        const bool shut = (float) since > halfBeatSamples || closed.volts > 0.65f;
        const float drain = (shut ? open.volts : 0.5f * (open.volts - side)) / 100.0e3f;
        open.volts -= dt * (drain + open.volts / 770.0e3f) / 1.0e-6f;
        side += dt * (shut ? -side / 100.0e3f : 0.5f * (open.volts - side) / 100.0e3f) / 0.47e-6f;

        chopper.drive (metal.high);
        const float o = chopper.pull (openPoint, open.volts - 2.0f * trickle, 33.0e3f, 4.4e-9f), c = chopper.pull (closedPoint, closed.volts - trickle, 33.0e3f, 4.4e-9f);
        const float both = 2.0f * filter.process (thin.high (o + c)).high;
        // Which of the two is heard, for the panel and the tests: they share the filter.
        const float all = open.volts + closed.volts;
        const float share = all > 1.0e-4f ? open.volts / all : 0.0f;
        return { both * share, both * (1.0f - share) };
    }
    static float gain (float knob) noexcept { return mixerGain (knob, 1.0f / 50.0f, 22.0e3f) / 50.0f; } // straight from an amplifier

private:
    Trigger closedTrigger, openTrigger;
    Charge closed, open;
    Chopper chopper;
    OnePole thin;
    Filter filter;
    float dt = 1.0e-5f, side = 0.0f, openPoint = 0.0f, closedPoint = 0.0f;
    int since = 0;
};
} // namespace omega::rd6
