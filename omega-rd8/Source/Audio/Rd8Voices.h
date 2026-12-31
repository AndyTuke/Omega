#pragma once

#include <Audio/DrumCircuit.h>

#include <algorithm>
#include <cmath>

// The TR-808's sound generators as arithmetic, from the values on its circuit diagram (docs/rd8/design.md): the parts are in
// Audio/DrumCircuit.h. Every voice is struck with a trigger's volts and gives volts, scaled to what the makers' chart says
// its own output socket gives, 3.5 V or so from top to bottom.
namespace omega::rd8
{
using namespace omega::circuit;

inline constexpr float supply = 13.5f; // volts: as far as an amplifier's output goes, both ways
// The capacitors given to a Chopper's points count the one the filter after it begins with, which is as good as grounded there.

// A capacitor a hit fills through a transistor, up to the trigger less its drop, and other things empty.
struct Held
{
    float volts = 0.0f, perVolt = 0.0f, fill = 0.1f; // perVolt: what a microampere takes off in a sample
    void prepare (double sampleRate, double farads, double fillSeconds) noexcept
    {
        volts = 0.0f;
        perVolt = (float) (1.0 / (sampleRate * farads));
        fill = (float) (1.0 - std::exp (-1.0 / (fillSeconds * sampleRate)));
    }
    void raise (float to) noexcept { volts += to > volts ? fill * (to - volts) : 0.0f; }
    void drain (float amperes) noexcept { volts -= perVolt * amperes; }
};

// One ringing filter. A transistor under it makes it start at over twice its note for the first few thousandths of a second,
// and its own output, turned over and sent back, is what DECAY is.
class BassDrum
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        trigger.prepare (sampleRate);
        ring.prepare (sampleRate, 0.015e-6, 1.0e6, supply, supply);
        edgeKeep = (float) std::exp (-1.0 / (67.3e-6 * sampleRate)); // .015 uF into 4.7k and 100k
        leakKeep = (float) std::exp (-1.0 / (33.0e-3 * sampleRate));
        edge = lastTrigger = leak = body = 0.0f;
        high = 0;
        thin.prepare (sampleRate, 3.4);
    }
    void hit (float volts) noexcept
    {
        trigger.fire (volts);
        strength = std::min (1.0f, volts / 4.0f);
        high = (int) (5.1e-3 * sampleRate); // the pulse, and 1M filling .1 uF to a transistor's threshold after it
    }

    // tune: how many times its own note; tone, decay: the knobs, 0 to 1.
    float next (float tune, float tone, float decay) noexcept
    {
        const float up = trigger.next();
        edge = edgeKeep * (edge + 0.955f * (up - lastTrigger));
        lastTrigger = up;
        float knock = edge + up * 4.7f / 104.7f;
        if (knock < 0.0f)
            knock = 0.71f * std::expm1 (knock); // a diode holds what goes below ground

        const bool started = high > 0;
        if (started && --high == 0)
            leak = -14.4f * strength; // the original always sends it whole, but has no soft hits
        else if (! started)
            leak *= leakKeep;
        const float pushed = started ? 0.6f * strength : leak; // through 1M

        // Under the filter: 6.8k, then 47k that the transistor shorts. Swung far below ground it conducts backwards a
        // little, which bends the note up while it is loud.
        const float under = started ? 0.0f : 47.0e3f / (1.0f + 47.0e3f * 4.0e-5f * std::clamp ((-0.87f * ring.middle() - 0.35f) * 2.0f, 0.0f, 1.0f));
        const float ground = 1.0f / (tune * tune / (6.8e3f + under) + 1.0f / 1.0e6f + 1.0f / 470.0e3f);
        const float back = 500.0e3f * decay / (500.0e3f * decay + 47.0e3f); // 47k with the knob's 500k across it, over 47k
        const float out = ring.next (knock, ground, pushed / 1.0e6f, back / 470.0e3f);

        const float series = 220.0f + 10.0e3f * (1.0f - tone) * 10.0e3f / (10.0e3f * (1.0f - tone) + 10.0e3f); // into .1 uF
        body += (1.0f - std::exp (-1.0f / (series * 0.1e-6f * (float) sampleRate))) * (out - body);
        return thin.high (body);
    }

private:
    Trigger trigger;
    RingingT ring;
    OnePole thin;
    double sampleRate = 96000.0;
    float edgeKeep = 0.9f, leakKeep = 0.999f, edge = 0.0f, lastTrigger = 0.0f, leak = 0.0f, body = 0.0f, strength = 1.0f;
    int high = 0;
};

// Two ringing filters, about an octave apart, which TONE crosses between, and the wires: noise cut out of an envelope whose
// height is SNAPPY.
class SnareDrum
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        trigger.prepare (sampleRate);
        edge.prepare (sampleRate, 0.0068e-6 * 675.0, 1.0f);
        lowRing.prepare (sampleRate, 0.027e-6, 0.056e-6, 820.0e3, supply, supply);  // 173 Hz
        highRing.prepare (sampleRate, 0.0068e-6, 0.015e-6, 1.0e6, supply, supply);  // 336 Hz
        wires.prepare (sampleRate, 0.6e-6, 0.16e-3); // marked .47, but two real machines rattle on for a quarter longer
        chopper.prepare (sampleRate, 0.022e-6, 2.2e6f, 100.0f);
        brush.tune (sampleRate, 2750.0, 0.73);
        thin.prepare (sampleRate, 590.0);
        smooth = point = 0.0f;
    }
    void hit (float volts) noexcept { trigger.fire (volts); }
    float next (float noise, float tone, float snappy) noexcept
    {
        const float dt = (float) (1.0 / sampleRate), pulse = trigger.volts(), up = trigger.next();
        const float low = lowRing.next (edge.next (up) + up * 0.0068f, 680.0f), high = highRing.next (up * 0.0215f, 2.2e3f);

        wires.raise (pulse * (1.0f + 10.0f * snappy) / 11.0f - 0.45f);
        wires.drain ((wires.volts - smooth) / 15.0e3f);
        smooth += dt / 0.1e-6f * ((wires.volts - smooth) - std::max (0.0f, smooth - trickle - point)) / 15.0e3f;
        chopper.drive (noise);
        const float hiss = thin.high (brush.process (chopper.pull (point, smooth - trickle, 15.0e3f, 5.5e-9f)).high);

        const float pot = 100.0e3f * tone * (1.0f - tone) + 100.0e3f;
        return 100.0e3f * (((1.0f - tone) * low + tone * high) / pot + hiss / 27.0e3f);
    }

private:
    Trigger trigger;
    Coupling edge;
    RingingT lowRing, highRing;
    Held wires;
    Chopper chopper;
    Filter brush;
    OnePole thin;
    double sampleRate = 96000.0;
    float smooth = 0.0f, point = 0.0f;
};

// A tom or, with the switch over, a conga: one ringing filter whose note is higher while it swings far, as two diodes then
// lie across its tuning resistor. The tom has a rumble of noise under it.
struct TomParts
{
    double first, second, tomSecond;      // farads: the two capacitors, and what the tom adds to the second
    double tomFirst;                      // ... and to the first
    double coupling, tomLoad, congaLoad;  // the trigger's way in: farads and ohms
    double rumbleHold;                    // farads
    double rumbleTop;                     // hertz
};
inline constexpr TomParts lowTomParts { 0.056e-6, 0.012e-6, 0.047e-6, 0.0, 0.0068e-6, 4.7e3, 1.137e3, 0.039e-6, 402.0 };
inline constexpr TomParts midTomParts { 0.027e-6, 0.012e-6, 0.027e-6, 0.0082e-6, 0.0027e-6, 6.8e3, 1.66e3, 0.033e-6, 482.0 };
inline constexpr TomParts hiTomParts  { 0.027e-6, 0.0056e-6, 0.022e-6, 0.0, 0.0027e-6, 5.6e3, 1.18e3, 0.033e-6, 723.0 };

class Tom
{
public:
    void prepare (double newSampleRate, const TomParts& p) noexcept
    {
        sampleRate = newSampleRate;
        parts = p;
        trigger.prepare (sampleRate);
        rumble.prepare (sampleRate, p.rumbleHold, 47.0e-6);
        soft.prepare (sampleRate, p.rumbleTop);
        thin.prepare (sampleRate, 72.0);
        setConga (conga);
    }
    void setConga (bool on) noexcept
    {
        conga = on;
        const double load = on ? parts.congaLoad : parts.tomLoad;
        edge.prepare (sampleRate, parts.coupling * (22.0e3 + load), (float) (load / (22.0e3 + load)));
        ring.prepare (sampleRate, parts.first + (on ? 0.0 : parts.tomFirst), parts.second + (on ? 0.0 : parts.tomSecond), 820.0e3, supply, supply);
    }
    bool isConga() const noexcept { return conga; }
    void hit (float volts) noexcept { trigger.fire (volts); }

    // tuning: the knob, up is higher. dark: noise with its top taken off.
    float next (float dark, float tuning) noexcept
    {
        const float pulse = trigger.volts(), knock = 0.6f * std::max (-0.15f, edge.next (trigger.next())); // its transistor is slower than a switch
        const float across = std::fabs (ring.middle());
        const float leak = 2.0e-6f * std::sinh (std::min (0.45f, across) / 0.034f); // of two germanium diodes
        const float diodes = leak / (std::max (1.0e-6f, across) + 600.0f * leak);
        const float out = ring.next (knock, 1.0f / (1.0f / (930.0f + 680.0f * (1.0f - tuning)) + diodes + 1.0f / 820.0e3f), 0.0f, 0.96f / 820.0e3f);

        rumble.raise (pulse - diode);
        const float base = std::max (0.0f, rumble.volts - 0.55f) / 2.2e6f;
        rumble.drain (base);
        const float gain = base > 1.0e-9f && ! conga ? 200.0f * 4.7e3f / (33.0e3f + thermal / base) : 0.0f;
        return thin.high (out + soft.low (0.18f * gain * dark) * 0.5f);
    }

private:
    TomParts parts = lowTomParts;
    Trigger trigger;
    Coupling edge;
    RingingT ring;
    Held rumble;
    OnePole soft, thin;
    double sampleRate = 96000.0;
    bool conga = false;
};

// The rim shot: two ringing filters knocked together and cut out of a very short envelope. The claves: one of the two,
// ringing longer.
class Rim
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        trigger.prepare (sampleRate);
        lowEdge.prepare (sampleRate, 0.01e-6 * 36.0e3, 0.175f);
        highEdge.prepare (sampleRate, 0.001e-6 * 14.7e3, 0.233f);
        lowRing.prepare (sampleRate, 0.0047e-6, 1.0e6, supply, supply); // 452 Hz
        envelope.prepare (sampleRate, 0.47e-6, 0.47e-3);
        chopper.prepare (sampleRate, 1.0, 2.2e6f); // 10 uF, fed through resistors, hardly moves in a hit; from a stiff source as here it would, and change the next one
        snap.tune (sampleRate, 590.0, 2.87);
        thin.prepare (sampleRate, 1000.0);
        point = 0.0f;
        setClaves (claves);
    }
    void setClaves (bool on) noexcept
    {
        claves = on;
        highRing.prepare (sampleRate, 0.0022e-6, on ? 0.0022e-6 : 0.0044e-6, 820.0e3, supply, supply); // 2.5 kHz, 1.8 kHz
        open = 0;
    }
    bool isClaves() const noexcept { return claves; }
    void hit (float volts) noexcept
    {
        trigger.fire (volts);
        open = (int) (0.12 * sampleRate);
    }
    float next() noexcept
    {
        const float pulse = trigger.volts(), up = trigger.next();
        const float low = lowRing.next (std::max (0.0f, lowEdge.next (up)), 5.6e3f);
        // What rings on is less than the values say, so that the claves are 20 dB down in 14 ms, as on two real machines.
        const float high = highRing.next (std::max (0.0f, highEdge.next (up)), claves ? 997.0f : 1.0e3f, 0.0f, claves ? 1.69e-6f : 0.0f);
        if (open == 0)
            return 0.0f; // a transistor shorts the output but for a while after each hit
        --open;
        const float shut = std::min (1.0f, (float) open / (0.02f * (float) sampleRate));
        envelope.raise (pulse - 0.6f);
        envelope.drain (std::max (0.0f, envelope.volts - trickle - point) / 10.0e3f);
        chopper.drive (0.0303f * low - 0.303f * high);
        const float cut = snap.process (chopper.pull (point, envelope.volts - trickle, 10.0e3f, 4.7e-9f)).high;
        return shut * thin.high (claves ? high : cut);
    }

private:
    Trigger trigger;
    Coupling lowEdge, highEdge;
    RingingT lowRing, highRing;
    Held envelope;
    Chopper chopper;
    Filter snap;
    OnePole thin;
    double sampleRate = 96000.0;
    float point = 0.0f;
    int open = 0;
    bool claves = false;
};

// Hands: noise round 1 kHz, opened by three quick teeth and a longer one, over a second noise that fades like a room's
// echo. Or maracas: the noise's top, swelling for a moment.
class Hands
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        trigger.prepare (sampleRate);
        band.prepare (sampleRate, 0.0047e-6, 100.0e3, supply, supply);
        edge.prepare (sampleRate, 5895.0); // .0018 uF round the 27k the noise comes in through
        clapThin.prepare (sampleRate, 1592.0);
        roomTop.prepare (sampleRate, 884.0);
        roomThin.prepare (sampleRate, 720.0);
        first.prepare (sampleRate, 0.018e-6, 0.1e-3);
        shaker.prepare (sampleRate, 0.1e-6, 0.3e-3);
        chopper.prepare (sampleRate, 0.022e-6, 1.0e6f);
        beads.tune (sampleRate, 10600.0, 2.27);
        opening = tooth = second = swell = point = 0.0f;
        teeth = 0;
        rise = (float) (1.0 - std::exp (-1.0 / (0.00015 * sampleRate)));
    }
    void setMaracas (bool on) noexcept { maracas = on; }
    bool isMaracas() const noexcept { return maracas; }
    void hit (float volts) noexcept
    {
        trigger.fire (volts);
        if (! maracas)
        {
            strength = volts / 4.0f;
            teeth = 3;
            wait = 0;
        }
    }
    // offset: how many times the original's length.
    float next (float noise, float offset) noexcept
    {
        const float dt = (float) (1.0 / sampleRate), pulse = maracas ? trigger.volts() : 0.0f, clapPulse = maracas ? 0.0f : trigger.volts();
        trigger.next();

        // ---- The clap
        if (teeth > 0 && --wait <= 0)
        {
            tooth = strength;
            wait = (int) (0.010 * sampleRate);
            fall = --teeth > 0 ? 0.0040f : 0.0230f * offset;
        }
        tooth -= tooth * std::min (1.0f, dt / fall);
        opening += rise * (tooth - opening);
        const float in = noise + 0.45f * edge.high (noise);
        const float round = band.next (0.0f, 7.3e3f, in / 27.0e3f);
        first.raise (clapPulse - 1.2f);
        first.drain ((first.volts - second) / 1.0e6f);
        second += dt / 0.047e-6f * ((first.volts - second) - std::max (0.0f, second - 0.1f) / offset) / 1.0e6f;
        const float room = std::max (0.0f, second - 0.1f); // a resistor to -15 V all but opens its transistor
        const float clap = clapThin.high (round * opening) + 0.55f * roomThin.high (roomTop.low (round * room));

        // ---- The maracas
        shaker.raise (pulse - 1.2f);
        shaker.drain (shaker.volts / 120.0e3f);
        swell += dt / 0.0024f * (shaker.volts - swell);
        chopper.drive (noise);
        const float shake = beads.process (chopper.pull (point, swell - trickle, 22.0e3f, 2.0e-9f)).high;
        return 8.0f * clap + shake;
    }

private:
    Trigger trigger;
    RingingT band;
    OnePole edge, clapThin, roomTop, roomThin;
    Held first, shaker;
    Chopper chopper;
    Filter beads;
    double sampleRate = 96000.0;
    float opening = 0.0f, tooth = 0.0f, fall = 0.004f, rise = 0.1f, strength = 0.0f, second = 0.0f, swell = 0.0f, point = 0.0f;
    int teeth = 0, wait = 0;
    bool maracas = false;
};

// Two of the six square waves, 540 and 800 Hz, chopped out of one envelope that begins with a drop, through one filter.
class Cowbell
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        trigger.prepare (sampleRate);
        fast.prepare (sampleRate, 0.47e-6, 0.47e-3);
        ring.prepare (sampleRate, 0.01e-6, 0.0033e-6, 470.0e3, supply, supply);
        slow = 0.0f;
        inputs = {};
    }
    void hit (float volts) noexcept { trigger.fire (volts); }
    float next (float firstWave, float secondWave) noexcept
    {
        const float dt = (float) (1.0 / sampleRate), pulse = trigger.volts();
        trigger.next();
        fast.raise (pulse - 2.0f * diode);
        const float open = std::max (0.0f, fast.volts - trickle);
        fast.drain ((fast.volts - slow) / 33.0e3f + open * (firstWave + secondWave) / 100.0e3f);
        slow += dt / 1.0e-6f * (fast.volts - slow) / 33.0e3f;

        // Each wave's transistor holds its side of 10k and .0022 uF to ground while the wave is up; let go, 100k pulls it up.
        float into = 0.0f, load = 1.0f / 2.2e3f;
        const float middle = ring.middle(), halfC = 0.5f * dt / 0.0022e-6f;
        const float waves[2] = { firstWave, secondWave };
        for (int i = 0; i < 2; ++i)
        {
            auto& s = inputs[(size_t) i];
            const float up = waves[i], g = up / 10.15e3f + (1.0f - up) / 110.0e3f, push = (1.0f - up) * open / 110.0e3f;
            const float share = 1.0f / (1.0f + g * halfC), history = share * (push - g * (s.volts + halfC * s.amperes));
            into += history;
            load += share * g;
            const float now = history - share * g * middle;
            s.volts += halfC * (now + s.amperes);
            s.amperes = now;
        }
        return ring.next (0.0f, 1.0f / load, into);
    }

private:
    struct Side { float volts = 0.0f, amperes = 0.0f; };
    Trigger trigger;
    Held fast;
    RingingT ring;
    std::array<Side, 2> inputs;
    double sampleRate = 96000.0;
    float slow = 0.0f;
};

// The six square waves through two filters, then three layers: a short bright one, a longer one, and the low band, which
// swells and stays as long as DECAY says. TONE sets the bright one against the other two.
class Cymbal
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        trigger.prepare (sampleRate);
        bright.prepare (sampleRate, 1.0e-6, 0.2e-3);
        middle.prepare (sampleRate, 1.0e-6, 0.2e-3);
        body.prepare (sampleRate, 1.0e-6, 0.2e-3);
        for (auto* c : { &brightCut, &middleCut, &bodyCut })
            c->prepare (sampleRate, 0.022e-6, 2.0e6f, 100.0f);
        first.prepare (sampleRate, 7092.0);
        brightFilter.tune (sampleRate, 8842.0, 4.4);
        middleFilter.tune (sampleRate, 8842.0, 1.0);
        bodyFilter.tune (sampleRate, 2498.0, 0.965);
        dull.prepare (sampleRate, 5300.0);
        brightThin.prepare (sampleRate, 723.0);
        middleThin.prepare (sampleRate, 1592.0);
        thin.prepare (sampleRate, 700.0);
        brightSecond = middleSecond = swell = 0.0f;
        points = {};
    }
    void hit (float volts) noexcept { trigger.fire (volts); }
    float next (const Metal& metal, float tone, float decay) noexcept
    {
        const float dt = (float) (1.0 / sampleRate), pulse = trigger.volts();
        trigger.next();
        for (auto* h : { &bright, &middle, &body })
            h->raise (pulse - 2.0f * diode);
        body.drain (body.volts / (470.0e3f + 2.0e6f * decay));
        const float after = std::max (0.0f, body.volts - diode), tap = after * 10.0f / 43.0f;

        brightCut.drive (metal.high);
        bright.drain ((bright.volts - brightSecond) / 22.0e3f + std::max (0.0f, bright.volts - trickle - points[0]) / 39.0e3f);
        brightSecond += dt / 2.2e-6f * (bright.volts - brightSecond) / 22.0e3f;
        const float a = 2.77f * brightFilter.process (first.high (brightCut.pull (points[0], bright.volts - trickle, 39.0e3f, 6.0e-9f))).high;

        middleCut.drive (metal.high);
        middle.drain ((middle.volts - middleSecond) / 33.0e3f);
        middleSecond += dt / 0.47e-6f * ((middle.volts - middleSecond) - std::max (0.0f, middleSecond - trickle - points[1])) / 33.0e3f;
        const float g1 = 1.0f / 33.0e3f, g2 = 1.0f / 40.7e3f;
        const float b = 2.0f * middleFilter.process (middleCut.pull (points[1], (middleSecond * g1 + tap * g2) / (g1 + g2) - trickle, 1.0f / (g1 + g2), 4.0e-9f)).high;

        bodyCut.drive (metal.low);
        swell += dt / 2.2e-6f * ((after - swell) / 33.0e3f - std::max (0.0f, swell - trickle - points[2]) / 22.0e3f);
        const float c = dull.low (bodyFilter.process (bodyCut.pull (points[2], swell - trickle, 22.0e3f, 3.0e-9f)).high);

        // The TONE knob's two ends each lie across one side.
        const float topLoad = 20.0e3f * tone + 1.0f, lowLoad = 2.2e3f + 20.0e3f * (1.0f - tone);
        const float top = brightThin.high (a) / 22.0e3f / (2.0f / 22.0e3f + 1.0f / topLoad) / 22.0e3f;
        const float low = (middleThin.high (b) / 10.0e3f + c / 110.0e3f) / (1.0f / 10.0e3f + 1.0f / 110.0e3f + 1.0f / lowLoad + 1.0f / 15.0e3f) / 15.0e3f;
        return 100.0e3f * thin.high (top + low);
    }

private:
    Trigger trigger;
    Held bright, middle, body;
    Chopper brightCut, middleCut, bodyCut;
    Filter brightFilter, middleFilter, bodyFilter;
    OnePole first, dull, brightThin, middleThin, thin;
    double sampleRate = 96000.0;
    float brightSecond = 0.0f, middleSecond = 0.0f, swell = 0.0f;
    std::array<float, 3> points {};
};

// Both hi-hats, from the same square waves, each with a gate and a filter of its own. The open one is let ring for as long as
// DECAY says and then shut; a closed one shuts it too.
class Hats
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        for (auto* t : { &openTrigger, &closedTrigger })
            t->prepare (sampleRate);
        open.prepare (sampleRate, 0.47e-6, 0.22e-3);
        closed.prepare (sampleRate, 0.47e-6, 0.22e-3);
        for (auto* c : { &openCut, &closedCut })
            c->prepare (sampleRate, 0.022e-6, 2.0e6f, 100.0f);
        openThin.prepare (sampleRate, 8683.0);
        closedThin.prepare (sampleRate, 10260.0);
        for (auto* f : { &openFilter, &closedFilter })
        {
            f->prepare (sampleRate);
            f->setResonance ((float) ((1.41 - 1.0 / 2.5) / 1.39));
        }
        toneNow = {};
        openPoint = closedPoint = 0.0f;
        since = 1 << 28;
    }
    void hitOpen (float volts) noexcept { openTrigger.fire (volts); since = 0; }
    void hitClosed (float volts) noexcept { closedTrigger.fire (volts); }

    struct Both { float open, closed; };
    // decay: the knob; tones: how many times the original's pitch each filter is at.
    Both next (const Metal& metal, float decay, float openTone, float closedTone) noexcept
    {
        const float up = closedTrigger.volts(), upOpen = openTrigger.volts();
        closedTrigger.next();
        openTrigger.next();
        open.raise (upOpen - diode);
        closed.raise (up - diode);
        since = std::min (since + 1, 1 << 28);

        // 10 uF filled through 100k and the knob's 2M up to a transistor's threshold, which shuts it.
        const bool shut = (float) since > (0.001f + 0.408f * (0.1f + 2.0f * decay)) * (float) sampleRate || closed.volts > 0.65f;
        open.drain (open.volts / 860.0e3f + (shut ? open.volts / 100.0e3f : 0.0f));
        closed.drain (std::max (0.0f, closed.volts - trickle - closedPoint) / 33.0e3f + std::max (0.0f, closed.volts - diode) / 330.0e3f);

        openCut.drive (metal.high);
        closedCut.drive (metal.high);
        if (openTone != toneNow[0])
            openFilter.setCutoff (7830.0f * (toneNow[0] = openTone));
        if (closedTone != toneNow[1])
            closedFilter.setCutoff (11700.0f * (toneNow[1] = closedTone));
        const float o = openThin.high (openFilter.process (openCut.pull (openPoint, open.volts - diode - trickle, 33.0e3f, 4.5e-9f)).high);
        const float c = closedThin.high (closedFilter.process (closedCut.pull (closedPoint, closed.volts - trickle, 33.0e3f, 4.0e-9f)).high);
        return { 100.0f / 39.0f * o, 100.0f / 33.0f * c };
    }

private:
    Trigger openTrigger, closedTrigger;
    Held open, closed;
    Chopper openCut, closedCut;
    OnePole openThin, closedThin;
    Filter openFilter, closedFilter;
    double sampleRate = 96000.0;
    float openPoint = 0.0f, closedPoint = 0.0f;
    std::array<float, 2> toneNow {};
    int since = 0;
};
} // namespace omega::rd8
