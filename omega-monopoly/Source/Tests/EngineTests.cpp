// Unit tests for the MonoPoly's engine: JUCE-free, so a plain executable run by CTest.

#include "Audio/MonoPolyEngine.h"

#include <Tests/RetriggerClick.h>
#include <Tests/TestSupport.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

namespace
{
using namespace omega::monopoly;
constexpr double rate = 96000.0;
int failures = 0;

// Four plain sawtooths in tune through an open filter, so that a test hears what it changes.
Settings plain()
{
    Settings s;
    for (size_t i = 0; i < s.knobs.size(); ++i)
        s.knobs[i] = knobSpecs[i].defaultValue;
    for (size_t i = 0; i < s.choices.size(); ++i)
        s.choices[i] = choiceSpecs[i].initially;
    s.knobs[detune] = s.knobs[envAmount] = s.knobs[keyTrack] = s.knobs[resonance] = 0.0f;
    s.knobs[cutoff] = 18000.0f;
    s.knobs[ampSustain] = 1.0f;
    s.knobs[ampRelease] = 0.02f;
    s.hostSync = false;
    return s;
}

struct Rig
{
    MonoPolyEngine engine;
    Settings s;
    double sampleRate;
    explicit Rig (const Settings& settings = plain(), double r = rate) : s (settings), sampleRate (r) { engine.prepare (r); apply(); }
    void apply() { engine.setSettings (s); }
    void set (Choice c, int to) { s.choices[(size_t) c] = to; apply(); }
    void on (int note) { engine.noteOn (note, 100); }
    void off (int note) { engine.noteOff (note); }
    std::vector<float> play (double seconds)
    {
        std::vector<float> out ((size_t) (seconds * sampleRate));
        for (auto& x : out)
            x = engine.tick();
        return out;
    }
    // The four oscillators' notes, 0 for one that is silent.
    std::array<int, 4> notes()
    {
        play (0.001);
        std::array<int, 4> n {};
        for (int v = 0; v < 4; ++v)
            n[(size_t) v] = engine.vcoIsOn (v) ? engine.noteOf (v) : 0;
        return n;
    }
};
using Four = std::array<int, 4>;

float peak (const std::vector<float>& s)
{
    float m = 0.0f;
    for (const float x : s)
        m = std::max (m, std::fabs (x));
    return m;
}
double power (const std::vector<float>& s, double hz, double r = rate) // of one frequency
{
    double re = 0.0, im = 0.0;
    for (size_t i = 0; i < s.size(); ++i)
    {
        const double window = 0.5 - 0.5 * std::cos (6.283185307 * (double) i / (double) s.size()), angle = 6.283185307 * hz * (double) i / r;
        re += window * s[i] * std::cos (angle);
        im += window * s[i] * std::sin (angle);
    }
    return 4.0 * (re * re + im * im) / ((double) s.size() * (double) s.size());
}
double decibels (double p) { return 10.0 * std::log10 (std::max (p, 1.0e-15)); }
double cents (double a, double b) { return 1200.0 * std::log2 (a / b); }
double keyHz (int note) { return 440.0 * std::exp2 ((note - 69) / 12.0); }
void only (Settings& s, int vco)
{
    for (int v = 0; v < 4; ++v)
        s.knobs[(size_t) (level1 + v)] = v == vco ? 0.8f : 0.0f;
}

void playsInTune()
{
    Rig rig;
    for (const int note : { 36, 60, 84 })
    {
        rig.on (note);
        rig.play (0.05);
        for (int v = 0; v < 4; ++v)
            CHECK (std::fabs (cents (rig.engine.hertzOf (v), keyHz (note))) < 4.0);
        rig.off (note);
    }
    rig.s.choices[octave2] = 0;
    rig.s.choices[octave3] = 3;
    rig.s.choices[transpose] = 2;
    rig.s.knobs[tune4] = 7.0f;
    rig.s.knobs[detune] = 0.0f;
    rig.apply();
    rig.on (60);
    rig.play (0.2);
    CHECK (std::fabs (cents (rig.engine.hertzOf (0), keyHz (72))) < 4.0);
    CHECK (std::fabs (cents (rig.engine.hertzOf (1), keyHz (60))) < 4.0);
    CHECK (std::fabs (cents (rig.engine.hertzOf (2), keyHz (96))) < 4.0);
    CHECK (std::fabs (cents (rig.engine.hertzOf (3), keyHz (79))) < 4.0);
    rig.s.knobs[detune] = 1.0f; // two go up and two go down
    rig.apply();
    rig.play (0.2);
    CHECK (cents (rig.engine.hertzOf (0), keyHz (72)) > 40.0 && cents (rig.engine.hertzOf (1), keyHz (60)) < -40.0);
}

void keysAreSharedOut()
{
    Rig rig;
    rig.on (60); rig.on (64); // UNISON: the last key, on all four; back to the one before when it goes
    CHECK ((rig.notes() == Four { 64, 64, 64, 64 }));
    rig.off (64);
    CHECK ((rig.notes() == Four { 60, 60, 60, 60 }));
    rig.off (60);
    CHECK ((rig.notes() == Four {}));

    rig.set (keyAssign, assignShare);
    rig.on (60);
    CHECK ((rig.notes() == Four { 60, 60, 60, 60 }));
    rig.on (64);
    CHECK ((rig.notes() == Four { 60, 60, 64, 64 }));
    rig.on (67);
    CHECK ((rig.notes() == Four { 60, 64, 67, 0 }));
    rig.on (70);
    CHECK ((rig.notes() == Four { 60, 64, 67, 70 }));
    for (const int n : { 60, 64, 67, 70 })
        rig.off (n);

    rig.set (keyAssign, assignPoly); // one after another, and on from where it stopped
    Four seen {};
    for (int i = 0; i < 5; ++i)
    {
        rig.on (60 + i);
        const auto n = rig.notes();
        CHECK (std::count (n.begin(), n.end(), 0) == 3 && n[(size_t) (i % 4)] == 60 + i);
        seen[(size_t) (i % 4)] = n[(size_t) (i % 4)];
        rig.off (60 + i);
    }
    Rig chord (rig.s);
    chord.on (48); chord.on (52); chord.on (55);
    CHECK ((chord.notes() == Four { 48, 52, 55, 0 }));
    chord.off (52); // AUTO DAMP takes it away
    CHECK ((chord.notes() == Four { 48, 0, 55, 0 }));
    chord.set (autoDamp, 0);
    chord.off (55); // and without, it goes on until a new note comes
    CHECK ((chord.notes() == Four { 48, 0, 55, 0 }));
    chord.on (59);
    CHECK ((chord.notes() == Four { 48, 0, 0, 59 }));
    chord.on (60); chord.on (61); chord.on (62); // a fifth takes an oscillator from another
    const auto n = chord.notes();
    CHECK (std::count (n.begin(), n.end(), 0) == 0 && std::count (n.begin(), n.end(), 62) == 1);
}

void remembersAChord()
{
    Rig rig;
    rig.set (keyAssign, assignPoly);
    rig.on (60); rig.on (65); rig.on (69);
    rig.set (keyAssign, assignChord);
    for (const int n : { 60, 65, 69 })
        rig.off (n);
    CHECK (rig.engine.chord().count == 3);
    rig.on (50);
    CHECK ((rig.notes() == Four { 50, 55, 59, 0 }));
    const auto copy = Chord::unpacked (rig.engine.chord().packed());
    CHECK (copy.count == 3 && copy.up[1] == 5 && copy.up[2] == 9);
}

void holds()
{
    Rig rig;
    rig.set (hold, 1);
    rig.on (60);
    rig.off (60);
    CHECK ((rig.notes() == Four { 60, 60, 60, 60 }));
    rig.set (hold, 0);
    CHECK ((rig.notes() == Four {}));
}

// SINGLE starts the envelopes only from silence, MULTIPLE at every key.
void triggers()
{
    for (const bool multiple : { false, true })
    {
        auto s = plain();
        s.choices[trigger] = multiple ? 0 : 1;
        s.knobs[ampSustain] = 0.0f;
        s.knobs[ampDecay] = 0.05f;
        Rig rig (s);
        rig.on (48);
        rig.play (0.3);
        rig.on (52);
        CHECK ((peak (rig.play (0.05)) > 0.05f) == multiple);
    }
}

void arpeggiates()
{
    const auto run = [] (Settings s, int steps)
    {
        s.knobs[mg2Rate] = 20.0f;
        Rig rig (s);
        for (const int n : { 60, 67, 64 })
            rig.on (n);
        std::vector<int> heard;
        bool before = false;
        for (int i = 0; i < 96000 && (int) heard.size() < steps; ++i)
        {
            rig.engine.tick();
            if (rig.engine.gateIsOn() && ! before)
                for (int v = 0; v < 4; ++v)
                    if (rig.engine.vcoIsOn (v))
                    {
                        heard.push_back (rig.engine.noteOf (v) + 1000 * v);
                        break;
                    }
            before = rig.engine.gateIsOn();
        }
        return heard;
    };
    using Notes = std::vector<int>;
    auto s = plain();
    s.choices[arpMode] = arpOn;
    CHECK ((run (s, 4) == Notes { 60, 64, 67, 60 }));
    s.choices[arpOrder] = orderDown;
    CHECK ((run (s, 4) == Notes { 67, 64, 60, 67 }));
    s.choices[arpOrder] = orderUpDown;
    CHECK ((run (s, 6) == Notes { 60, 64, 67, 64, 60, 64 }));
    s.choices[arpOrder] = orderUp;
    s.choices[arpRange] = 1;
    CHECK ((run (s, 7) == Notes { 60, 64, 67, 72, 76, 79, 60 }));
    s.choices[arpRange] = 0;
    s.choices[keyAssign] = assignPoly; // each note is the next oscillator's
    CHECK ((run (s, 5) == Notes { 60, 1064, 2067, 3060, 64 }));

    // LATCH goes on after the keys, until a new chord takes over; ON stops with them.
    for (const int mode : { (int) arpOn, (int) arpLatch })
    {
        auto l = plain();
        l.choices[arpMode] = mode;
        Rig rig (l);
        rig.on (60);
        rig.play (0.1);
        rig.off (60);
        rig.play (0.1);
        CHECK ((peak (rig.play (0.5)) > 0.05f) == (mode == arpLatch));
        rig.on (72);
        rig.play (0.5);
        CHECK (rig.engine.noteOf (0) == 72);
        rig.off (72);
        rig.set (arpMode, arpOff);
        rig.play (0.2);
        CHECK (peak (rig.play (0.2)) < 1.0e-3f);
    }
}

void arpeggioFollowsTheSong()
{
    auto s = plain();
    s.choices[arpMode] = arpOn;
    s.knobs[mg2Rate] = 0.05f;
    s.hostSync = true;
    Rig rig (s);
    rig.on (60);
    int steps = 0;
    bool before = false;
    for (int i = 0; i < 96000; ++i) // two beats
    {
        if (i % 512 == 0)
            rig.engine.setHostTransport (2.0 * i / 96000.0, 120.0, true);
        rig.engine.tick();
        steps += rig.engine.gateIsOn() && ! before;
        before = rig.engine.gateIsOn();
    }
    CHECK (steps == 8);
}

// EFFECTS: slaves start over with their master, and are bent by it, while the master keeps its pitch.
void effectsBindOscillators()
{
    auto s = plain();
    only (s, 1);
    s.knobs[tune2] = 6.3f;
    s.knobs[crossMod] = 0.0f;
    s.knobs[freqMod] = 0.0f;
    const auto loudestAt = [] (Settings with, double hz)
    {
        Rig rig (with);
        rig.on (60);
        rig.play (0.1);
        return decibels (power (rig.play (0.3), hz));
    };
    const double own = keyHz (60) * std::exp2 (6.3 / 12.0);
    CHECK (loudestAt (s, own) > -30.0 && loudestAt (s, keyHz (60)) < -60.0);
    s.choices[effects] = 1; // SYNC: it takes VCO 1's pitch
    std::printf ("  synched: %.0f dB at the master's pitch, %.0f at its own\n", loudestAt (s, keyHz (60)), loudestAt (s, own));
    CHECK (loudestAt (s, keyHz (60)) > -40.0 && loudestAt (s, own) < -50.0);

    // DOUBLE parts them: VCO 4 follows 3, and VCO 3 nobody.
    only (s, 2);
    s.knobs[tune2] = 0.0f;
    s.knobs[tune3] = 6.3f;
    CHECK (loudestAt (s, own) < -50.0);
    s.choices[modPairs] = 0;
    CHECK (loudestAt (s, own) > -30.0);

    // FREQ MOD and X-MOD move the slaves only.
    for (const bool cross : { false, true })
    {
        auto m = plain();
        m.choices[effects] = 1;
        m.choices[modMode] = cross ? modeXMod : modeSync;
        m.knobs[crossMod] = cross ? 0.7f : 0.0f;
        m.knobs[freqMod] = cross ? 0.0f : 0.7f;
        m.knobs[filterSustain] = 1.0f;
        Rig rig (m);
        rig.on (60);
        rig.play (0.1);
        double lowest = 1.0e9, highest = 0.0;
        for (int i = 0; i < 9600; ++i)
        {
            rig.engine.tick();
            lowest = std::min (lowest, rig.engine.hertzOf (1));
            highest = std::max (highest, rig.engine.hertzOf (1));
            CHECK (std::fabs (cents (rig.engine.hertzOf (0), keyHz (60))) < 4.0);
        }
        CHECK (cross ? highest > 2.0 * lowest : lowest > 1.5 * keyHz (60));
    }
}

void wheelsReachTheirPlaces()
{
    for (const int place : { (int) toFilter, (int) toPitch, (int) toVco })
        for (const bool fx : { false, true })
        {
            auto s = plain();
            s.choices[bendTo] = place;
            s.choices[effects] = fx ? 1 : 0;
            s.choices[modMode] = modeXMod;
            s.knobs[bendAmount] = 1.0f;
            s.knobs[crossMod] = s.knobs[freqMod] = 0.0f;
            Rig rig (s);
            rig.on (60);
            rig.engine.setPitchBend (1.0f);
            rig.play (0.2);
            const double first = cents (rig.engine.hertzOf (0), keyHz (60)), second = cents (rig.engine.hertzOf (1), keyHz (60));
            CHECK (std::fabs (first - (place == toPitch || (place == toVco && ! fx) ? 1200.0 : 0.0)) < 5.0);
            CHECK (std::fabs (second - (place == toPitch || (place == toVco && fx) ? 1200.0 : 0.0)) < 5.0);
        }
}

void pulsesHaveTheirWidths()
{
    // A square has no second harmonic; a narrow pulse nearly as much of it as of the first.
    const auto second = [] (int wave, float knobValue)
    {
        auto s = plain();
        only (s, 0);
        s.choices[wave1] = wave;
        s.knobs[pulseWidth] = s.knobs[pwmAmount] = knobValue;
        s.choices[pwmSource] = pwmEnv;
        s.knobs[filterSustain] = 1.0f;
        Rig rig (s);
        rig.on (60);
        rig.play (0.1);
        const auto heard = rig.play (0.3);
        return decibels (power (heard, 2 * keyHz (60)) / power (heard, keyHz (60)));
    };
    for (const int wave : { (int) wavePw, (int) wavePwm })
    {
        CHECK (second (wave, 0.0f) < -40.0);
        CHECK (second (wave, 1.0f) > -3.0);
    }
}

// ---- Nothing clicks, nothing blows up

void newNotesDoNotClick()
{
    for (int assign = 0; assign < 4; ++assign)
        for (const int trig : { 0, 1 })
        {
            auto s = plain();
            s.choices[keyAssign] = assign;
            s.choices[trigger] = trig;
            for (int v = 0; v < 4; ++v)
                s.choices[(size_t) (wave1 + v)] = waveTriangle;
            s.knobs[cutoff] = 150.0f;
            s.knobs[envAmount] = 0.1f;
            s.knobs[ampRelease] = 0.4f;
            Rig rig (s);
            double click = 0.0, loud = 0.0;
            omega::tests::ClickFilter first (rate);
            for (int go = 0; go < 24; ++go)
            {
                rig.on (36 + go % 3);
                for (int i = 0; i < 14400 + 77 * go; ++i)
                {
                    const double x = rig.engine.tick(), high = std::fabs (first.process (x));
                    loud = std::max (loud, std::fabs (x));
                    if (go > 0 && i < 960)
                        click = std::max (click, high);
                }
                rig.off (36 + go % 3);
                for (int i = 0; i < 2000; ++i)
                    first.process (rig.engine.tick());
            }
            const double db = 20.0 * std::log10 (click / loud);
            std::printf ("  note over note, %s, %s: %.0f dB\n", choiceSpecs[keyAssign].labels[assign], choiceSpecs[trigger].labels[trig], db);
            CHECK (db < -40.0);
        }
}

void switchesDoNotClick()
{
    for (int c = 0; c < numChoices; ++c)
    {
        if (c == keyAssign || c == hold || c == trigger || c == autoDamp || (c >= arpRange && c <= arpMode))
            continue;
        auto s = plain();
        s.knobs[cutoff] = 250.0f;
        s.knobs[modWheel] = 1.0f;
        if (c == freqModSource || c == modMode || c == modPairs)
            s.choices[effects] = 1;
        Rig rig (s);
        rig.engine.setPitchBend (0.5f);
        rig.on (36);
        omega::tests::ClickFilter filter (rate);
        double click = 0.0, loud = 0.0;
        for (int n = 0; n < 96000; ++n)
        {
            if (n > 20000 && n % 7001 == 0)
                rig.set ((Choice) c, (rig.s.choices[(size_t) c] + 1) % choiceSpecs[c].count);
            const double x = rig.engine.tick(), high = std::fabs (filter.process (x));
            if (n > 10000)
            {
                loud = std::max (loud, std::fabs (x));
                click = std::max (click, high);
            }
        }
        const double db = 20.0 * std::log10 (click / loud);
        if (db > -40.0)
            std::printf ("  %s: %.0f dB\n", choiceSpecs[c].name, db);
        CHECK (db < -34.0);
    }
}

void safeAtEverySetting()
{
    std::uint32_t dice = 0x1234;
    const auto roll = [&] { dice = dice * 1664525u + 1013904223u; return (float) (dice >> 8) / 16777216.0f; };
    for (const double r : { 16000.0, 88200.0, 192000.0 })
        for (int go = 0; go < 60; ++go)
        {
            Settings s;
            const auto shuffle = [&]
            {
                for (int k = 0; k < numKnobs; ++k)
                    s.knobs[(size_t) k] = go % 3 == 0 ? (roll() < 0.5f ? knobSpecs[k].min : knobSpecs[k].max) : knobSpecs[k].min + roll() * (knobSpecs[k].max - knobSpecs[k].min);
                for (int c = 0; c < numChoices; ++c)
                    s.choices[(size_t) c] = (int) (roll() * ((float) choiceSpecs[c].count - 0.001f));
            };
            shuffle();
            s.hostSync = false;
            Rig rig (s, r);
            for (int part = 0; part < 4; ++part)
            {
                for (int n = 0; n < 3; ++n)
                    rig.on (20 + (int) (roll() * 100.0f));
                const auto heard = rig.play (0.04);
                CHECK (std::all_of (heard.begin(), heard.end(), [] (float x) { return std::isfinite (x) && std::fabs (x) <= 1.0f; }));
                shuffle();
                rig.s = s;
                rig.apply();
            }
        }
}

void everyKnobIsHeard()
{
    for (int k = 0; k < numKnobs; ++k)
    {
        const auto with = [k] (float value)
        {
            auto s = plain();
            s.knobs[noiseLevel] = 0.1f;
            s.knobs[cutoff] = 700.0f;
            s.knobs[resonance] = 0.4f;
            s.knobs[envAmount] = 0.4f;
            s.knobs[ampSustain] = 0.6f;
            s.knobs[modWheel] = 0.6f;
            s.choices[wave1] = wavePwm;
            s.choices[wave3] = wavePw;
            s.choices[effects] = 1;
            s.choices[modMode] = modeBoth;
            s.knobs[(size_t) k] = value;
            Rig rig (s);
            rig.engine.setPitchBend (0.7f);
            rig.on (48);
            rig.play (0.15);
            rig.on (40);
            auto a = rig.play (0.15);
            rig.off (40);
            rig.off (48);
            const auto b = rig.play (0.15);
            a.insert (a.end(), b.begin(), b.end());
            return a;
        };
        const auto low = with (knobSpecs[k].min), high = with (knobSpecs[k].max);
        double sum = 0.0;
        for (size_t i = 0; i < low.size(); ++i)
            sum += std::fabs (low[i] - high[i]);
        if (k != mg2Rate) // heard only in PWM's third position and the arpeggiator
        {
            if (sum / (double) low.size() < 1.0e-3)
                std::printf ("  not heard: %s\n", knobSpecs[k].id);
            CHECK (sum / (double) low.size() > 1.0e-3);
        }
    }
}

// Played by another instrument's cables alone: its pitch, its trigger, and the keys' turn again afterwards.
void socketsWork()
{
    const auto cable = [] (Rig& rig, int input, int source) { rig.engine.patchBay().setCable (input, source + 1); rig.engine.patchBay().resolveIfChanged(); };
    Rig rig;
    cable (rig, inCv, omega::PatchBay::fiveVoltSource); // 5 V: five octaves over the low C
    CHECK (peak (rig.play (0.1)) < 1.0e-4f);
    cable (rig, inTrig, omega::PatchBay::fiveVoltSource);
    CHECK (peak (rig.play (0.2)) > 0.05f && rig.engine.gateIsOn());
    for (int v = 0; v < 4; ++v)
        CHECK (rig.engine.vcoIsOn (v) && std::fabs (cents (rig.engine.hertzOf (v), keyHz (96))) < 10.0);
    rig.engine.patchBay().setCable (inTrig, 0);
    rig.engine.patchBay().resolveIfChanged();
    rig.play (0.5);
    CHECK (! rig.engine.gateIsOn() && peak (rig.play (0.1)) < 1.0e-3f);

    // What it sends: the key's volts, a gate, and a gap where a second key starts the envelopes over.
    Rig sends;
    sends.set (trigger, 0);
    sends.on (48);
    sends.play (0.1);
    CHECK (std::fabs (sends.engine.patchBay().readOutput (outCv) - 1.0f) < 0.01f && sends.engine.patchBay().readOutput (outTrig) > 4.0f);
    sends.on (60);
    sends.play (0.0005);
    CHECK (sends.engine.patchBay().readOutput (outTrig) < 1.0f);
    sends.play (0.1);
    CHECK (std::fabs (sends.engine.patchBay().readOutput (outCv) - 2.0f) < 0.01f && sends.engine.patchBay().readOutput (outTrig) > 4.0f);
}
} // namespace

int main()
{
    for (auto* test : { playsInTune, keysAreSharedOut, remembersAChord, holds, triggers, arpeggiates, arpeggioFollowsTheSong, effectsBindOscillators,
                        wheelsReachTheirPlaces, pulsesHaveTheirWidths, newNotesDoNotClick, switchesDoNotClick, safeAtEverySetting, everyKnobIsHeard, socketsWork })
        test();
    std::printf (failures == 0 ? "All MonoPoly engine tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
