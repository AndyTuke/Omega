// Unit tests for the Pro-1's engine: JUCE-free, so a plain executable run by CTest.

#include "Audio/Pro1Engine.h"

#include <Tests/RetriggerClick.h>
#include <Tests/TestSupport.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

namespace
{
using namespace omega::pro1;
constexpr double rate = 96000.0;
int failures = 0;

// One plain sawtooth through an open filter, so that a test hears what it changes.
Settings plain()
{
    Settings s;
    for (size_t i = 0; i < s.knobs.size(); ++i)
        s.knobs[i] = knobSpecs[i].defaultValue;
    for (size_t i = 0; i < s.on.size(); ++i)
        s.on[i] = switchSpecs[i].initially;
    for (size_t i = 0; i < s.sources.size(); ++i)
        s.sources[i] = busOff;
    s.knobs[lfoAmount] = s.knobs[envAmount] = s.knobs[keyboardAmount] = s.knobs[resonance] = 0.0f;
    s.knobs[oscBFrequency] = 0.0f;
    s.knobs[cutoff] = 18000.0f;
    s.knobs[ampSustain] = 1.0f;
    s.hostSync = false;
    return s;
}

struct Rig
{
    Pro1Engine engine;
    Settings s;
    double sampleRate;
    explicit Rig (const Settings& settings = plain(), double r = rate) : s (settings), sampleRate (r) { engine.prepare (r); apply(); }
    void apply() { engine.setSettings (s); }
    std::vector<float> play (double seconds)
    {
        std::vector<float> out ((size_t) (seconds * sampleRate));
        for (auto& x : out)
            x = engine.tick();
        return out;
    }
    void cable (int input, int output) { engine.patchBay().setCable (input, omega::PatchBay::sourceOfOutput (output) + 1); engine.patchBay().resolveIfChanged(); }
    float out (int output) const { return engine.patchBay().readOutput (output); }
};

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

// The pitch heard: rising crossings of the sound after it is made round.
double pitchOf (const std::vector<float>& s, double r = rate)
{
    double first = -1.0, last = 0.0;
    int cycles = 0;
    for (size_t i = 1; i < s.size(); ++i)
        if (s[i - 1] <= 0.0f && s[i] > 0.0f)
        {
            last = (double) i - s[i] / (s[i] - s[i - 1]);
            first < 0.0 ? (void) (first = last) : (void) ++cycles;
        }
    return cycles > 0 ? cycles * r / (last - first) : 0.0;
}
double keyHz (int note) { return 440.0 * std::exp2 ((note - 69) / 12.0); }

// ---- The two shared blocks made for it

void synchedOscillatorIsClean()
{
    // Everything that is not a harmonic is aliasing. The master sets the pitch, whatever the slave does.
    for (const double ratio : { 0.0, 1.37, 2.61, 5.83 })
        for (const double hz : { 220.0, 1760.0 })
        {
            omega::SyncOscillator master, slave;
            master.prepare (rate);
            slave.prepare (rate);
            std::vector<float> saw (19200), pulse (19200);
            for (size_t i = 0; i < saw.size(); ++i)
            {
                master.next (hz, 0.5);
                slave.next (ratio > 0.0 ? hz * ratio : hz, 0.3, ratio > 0.0 ? master.getWrap() : -1.0);
                saw[i] = slave.getSaw();
                pulse[i] = slave.getPulse();
            }
            double worst = 0.0, best = 0.0;
            for (const auto* s : { &saw, &pulse })
                for (int n = 1; n < 8; ++n)
                {
                    best = std::max (best, power (*s, hz * n));
                    for (const double part : { 0.31, 0.5, 0.73 })
                        worst = std::max (worst, power (*s, hz * (n - 1 + part)));
                }
            std::printf ("  sync x%.2f at %4.0f Hz: between harmonics %.0f dB\n", ratio, hz, decibels (worst / best));
            CHECK (decibels (worst / best) < (hz < 1000.0 ? -75.0 : -55.0));
            CHECK (peak (saw) < 1.3f && peak (pulse) < 1.3f);
        }
    // A pulse of no width and of full width is a steady voltage.
    for (const double width : { 0.0, 1.0 })
    {
        omega::SyncOscillator o;
        o.prepare (rate);
        for (int i = 0; i < 2000; ++i)
            o.next (440.0, width);
        CHECK (std::fabs (o.getPulse() - (width > 0.5 ? 1.0f : -1.0f)) < 1.0e-6f);
    }
}

void envelopeTakesItsTimes()
{
    for (const double seconds : { 0.002, 0.05, 1.0 })
    {
        omega::AdsrEnvelope e;
        e.prepare (rate);
        e.setTimes (seconds, seconds, seconds);
        e.setSustain (0.4f);
        e.setGate (true);
        int rise = 0;
        float top = 0.0f;
        while (rise < 400000 && top < 0.95f)
        {
            top = std::max (top, e.next());
            ++rise;
        }
        CHECK (top >= 0.95f && rise / rate < 1.3 * seconds + 0.002);
        for (int i = 0; i < (int) (1.5 * seconds * rate) + 500; ++i)
            e.next();
        const float held = e.next();
        CHECK (std::fabs (held - 0.4f) < 0.01f);
        e.setGate (false);
        for (int i = 0; i < (int) (seconds * rate) + 150; ++i)
            e.next();
        CHECK (e.next() < 0.006f);
    }
}

// ---- The voice

void playsInTune()
{
    for (const double r : { 88200.0, 96000.0, 192000.0 })
        for (const int note : { 36, 60, 84 })
        {
            auto s = plain();
            s.knobs[cutoff] = (float) keyHz (note); // round, so that crossings are cycles
            Rig rig (s, r);
            rig.engine.noteOn (note, 100);
            rig.play (0.2);
            const double hz = pitchOf (rig.play (0.6), r);
            CHECK (std::fabs (cents (hz, keyHz (note))) < 6.0); // it drifts by two or three
        }
    for (int octave = 0; octave < 4; ++octave)
    {
        auto s = plain();
        s.oscAOctave = octave;
        Rig rig (s);
        rig.engine.noteOn (60, 100);
        rig.play (0.05);
        CHECK (std::fabs (cents (rig.engine.pitchOfA(), keyHz (60) * std::exp2 (octave - 2.0))) < 5.0);
    }
    // The filter whistles by itself, and with KEYBOARD AMOUNT full it can be played.
    for (const int note : { 48, 60, 72 })
    {
        auto s = plain();
        s.knobs[oscALevel] = 0.0f;
        s.knobs[noiseLevel] = 0.02f;
        s.knobs[resonance] = s.knobs[keyboardAmount] = 1.0f;
        s.knobs[cutoff] = (float) keyHz (60);
        Rig rig (s);
        rig.engine.noteOn (note, 100);
        rig.play (0.7);
        const auto heard = rig.play (0.3);
        CHECK (std::fabs (cents (pitchOf (heard), keyHz (note))) < 25.0 && peak (heard) > 0.01f);
    }
}

void keysHaveTheirPriorities()
{
    const auto hears = [] (Rig& rig, int note) { rig.play (0.02); return std::fabs (cents (rig.engine.pitchOfA(), keyHz (note))) < 10.0; };
    Rig normal;
    normal.engine.noteOn (60, 100);
    normal.engine.noteOn (67, 100);
    CHECK (hears (normal, 60));
    normal.engine.noteOn (55, 100);
    CHECK (hears (normal, 55));
    normal.engine.noteOff (55);
    CHECK (hears (normal, 60) && normal.engine.gateIsOn());
    normal.engine.noteOff (60);
    normal.engine.noteOff (67);
    normal.play (0.01);
    CHECK (! normal.engine.gateIsOn());

    auto s = plain();
    s.on[retrigger] = true;
    s.knobs[ampDecay] = 0.05f;
    s.knobs[ampSustain] = 0.0f;
    Rig last (s);
    last.engine.noteOn (60, 100);
    last.play (0.2);
    CHECK (last.out (outAmpEnv) < 0.05f);
    last.engine.noteOn (67, 100);
    CHECK (hears (last, 67) && last.out (outAmpEnv) > 0.5f); // it starts again though a key was down
    last.engine.noteOff (67);
    CHECK (hears (last, 60));
    normal.s.knobs[ampDecay] = 0.05f;
    normal.s.knobs[ampSustain] = 0.0f;
    normal.apply();
    normal.engine.noteOn (60, 100);
    normal.play (0.2);
    normal.engine.noteOn (55, 100);
    normal.play (0.01);
    CHECK (normal.out (outAmpEnv) < 0.05f); // and in NORMAL it does not

    // AUTO glides only from a key still down.
    s = plain();
    s.on[glideAuto] = true;
    s.knobs[glide] = 0.8f;
    Rig slides (s);
    slides.engine.noteOn (48, 100);
    slides.play (0.01);
    slides.engine.noteOff (48);
    slides.engine.noteOn (72, 100);
    CHECK (hears (slides, 72));
    slides.engine.noteOn (60, 100);
    CHECK (! hears (slides, 60));
    slides.play (3.0);
    CHECK (hears (slides, 60));
}

// ---- The arpeggiator and the sequencer

// The notes that come out, one for each time the gate opens.
std::vector<int> notesOf (Rig& rig, double seconds)
{
    std::vector<int> notes;
    bool was = false;
    int since = 0;
    for (int i = 0; i < (int) (seconds * rate); ++i)
    {
        rig.engine.tick();
        const bool gate = rig.engine.gateIsOn();
        since = gate && ! was ? 1 : since > 0 ? since + 1 : 0;
        if (since == 200)
            notes.push_back (36 + (int) std::lround (12.0 * rig.out (outKeyboard)));
        was = gate;
    }
    return notes;
}
bool same (const std::vector<int>& got, std::vector<int> wanted)
{
    const bool ok = got.size() >= wanted.size() && std::equal (wanted.begin(), wanted.end(), got.begin());
    if (! ok)
    {
        std::printf ("  got");
        for (const int n : got)
            std::printf (" %d", n);
        std::printf ("\n");
    }
    return ok;
}

void arpeggiates()
{
    auto s = plain();
    s.knobs[lfoRate] = 20.0f;
    s.arpeggio = arpUp;
    Rig up (s);
    for (const int n : { 67, 60, 64 })
        up.engine.noteOn (n, 100);
    CHECK (same (notesOf (up, 0.5), { 60, 64, 67, 60, 64, 67, 60 }));
    s.arpeggio = arpUpDown;
    Rig both (s);
    for (const int n : { 67, 60, 64 })
        both.engine.noteOn (n, 100);
    CHECK (same (notesOf (both, 0.5), { 60, 64, 67, 64, 60, 64, 67, 64 }));
    both.s.on[record] = true; // it keeps them
    both.apply();
    for (const int n : { 67, 60, 64 })
        both.engine.noteOff (n);
    CHECK (notesOf (both, 0.5).size() >= 9);
    both.s.on[record] = false;
    both.apply();
    CHECK (notesOf (both, 0.5).size() <= 1);
    CHECK (peak (both.play (1.0)) < 0.5f && ! both.engine.gateIsOn());
}

void remembersNotes()
{
    auto s = plain();
    s.knobs[lfoRate] = 20.0f;
    Rig rig (s);
    const auto tap = [&] (int n) { rig.engine.noteOn (n, 100); rig.play (0.01); rig.engine.noteOff (n); rig.play (0.01); };
    rig.s.on[record] = true;
    rig.apply();
    rig.s.bank = bank2;
    rig.apply();
    CHECK (rig.engine.noteMemory().count (1) == 20); // nothing is lost before the first note
    tap (50);
    tap (57);
    rig.s.on[record] = false; // a rest
    rig.apply();
    rig.s.on[record] = true;
    rig.apply();
    tap (62);
    CHECK (rig.engine.noteMemory().count (1) == 4 && rig.engine.noteMemory().count (0) == 20);
    rig.s.bank = bankOff;
    rig.apply();
    rig.s.on[record] = false;
    rig.apply();
    rig.play (0.1);
    CHECK (! rig.engine.gateIsOn());
    rig.s.bank = bank2;
    rig.apply();
    CHECK (rig.engine.isSwitchedOn());
    CHECK (same (notesOf (rig, 0.6), { 50, 57, 62, 50, 57, 62 }));
    rig.engine.noteOn (63, 100); // three up from middle C
    const auto moved = notesOf (rig, 0.6);
    CHECK (std::count (moved.begin(), moved.end(), 53) > 1 && std::count (moved.begin(), moved.end(), 50) == 0);
    rig.engine.setRunning (true, false); // the song stops
    rig.play (0.1);
    CHECK (notesOf (rig, 0.5).empty());

    omega::pro1::NoteMemory full;
    for (int i = 0; i < 65; ++i)
        full.add (0, (std::uint8_t) (i + 10));
    CHECK (full.count (0) == 1 && full.notes[0][0] == 74); // one too many
}

void followsTheSong()
{
    auto s = plain();
    s.hostSync = true;
    s.bank = bank1;
    Rig rig (s);
    rig.engine.setRunning (true, false);
    CHECK (notesOf (rig, 0.3).empty());
    for (const int from : { 0, 7, 23 }) // steps into the song
    {
        rig.engine.setHostTransport (0.0, 120.0, false);
        rig.engine.setRunning (true, false);
        rig.play (0.05);
        rig.engine.setRunning (true, true);
        double ppq = from * 0.25 - 0.01;
        std::vector<int> heard;
        for (int block = 0; block < 100; ++block)
        {
            rig.engine.setHostTransport (ppq, 120.0, true);
            for (int i = 0; i < 480; ++i)
            {
                rig.engine.tick();
                if (rig.engine.gateIsOn() && (heard.empty() || heard.back() != rig.engine.playStep()))
                    heard.push_back (rig.engine.playStep());
            }
            ppq += 480.0 / rate * 2.0;
        }
        CHECK (heard.size() >= 3 && heard[0] == from % 20 && heard[1] == (from + 1) % 20);
    }
}

// ---- Modulation and sockets

void everyRouteArrives()
{
    // Each destination hears each source directly, and by the wheel only when the wheel is up.
    for (int d = 0; d < numDestinations; ++d)
        for (int source = 0; source < 3; ++source)
        {
            const auto heard = [&] (int bus, bool directRoute, float wheel)
            {
                auto s = plain();
                s.knobs[oscBLevel] = 0.8f;
                s.on[oscAPulse] = s.on[oscBPulse] = true;
                s.on[oscASaw] = false;
                s.knobs[cutoff] = 900.0f;
                s.knobs[filterSustain] = 0.5f;
                s.knobs[oscBFrequency] = 4.0f;
                s.knobs[(size_t) (filEnvAmount + source)] = 0.8f;
                s.on[(size_t) (envByWheel + source)] = ! directRoute;
                s.sources[(size_t) d] = bus;
                s.knobs[modWheel] = wheel;
                Rig rig (s);
                rig.engine.noteOn (48, 100);
                return rig.play (0.25);
            };
            const auto differs = [] (const std::vector<float>& a, const std::vector<float>& b)
            {
                double sum = 0.0, all = 0.0;
                for (size_t i = 0; i < a.size(); ++i)
                {
                    sum += (double) (a[i] - b[i]) * (a[i] - b[i]);
                    all += (double) a[i] * a[i];
                }
                return sum > 1.0e-4 * all;
            };
            const auto none = heard (busOff, true, 1.0f);
            CHECK (differs (heard (busDirect, true, 0.0f), none));
            CHECK (differs (heard (busWheel, false, 1.0f), none));
            CHECK (! differs (heard (busWheel, false, 0.0f), none));
            CHECK (! differs (heard (busDirect, false, 1.0f), none));
        }
}

void socketsWork()
{
    // The original's own trick: a cable in OSC CV takes the keyboard's place.
    Rig rig;
    rig.engine.noteOn (72, 100);
    rig.cable (inOscCv, outAmpEnv); // 5 V: five octaves over the low C
    rig.play (0.2);
    CHECK (std::fabs (cents (rig.engine.pitchOfA(), keyHz (36) * 32.0)) < 10.0);

    auto s = plain();
    s.on[repeatExternal] = true;
    s.knobs[lfoRate] = 10.0f;
    Rig repeats (s);
    CHECK (notesOf (repeats, 0.5).empty()); // no key, no sound
    repeats.engine.noteOn (60, 100);
    CHECK (notesOf (repeats, 1.0).size() >= 9);
    Rig clocked (s);
    clocked.s.on[lfoPulse] = true;
    clocked.s.on[lfoTriangle] = false;
    clocked.apply();
    clocked.cable (inGateClock, outLfo);
    CHECK (notesOf (clocked, 1.0).size() >= 9); // the socket opens the gate by itself
    Rig byCable; // REPEAT/EXT off: a cable is enough
    byCable.s.on[lfoPulse] = true;
    byCable.s.on[lfoTriangle] = false;
    byCable.s.knobs[lfoRate] = 10.0f;
    byCable.apply();
    byCable.cable (inGateClock, outLfo);
    CHECK (notesOf (byCable, 1.0).size() >= 9);
    s = plain();
    s.on[drone] = true;
    Rig drones (s);
    drones.play (0.1);
    CHECK (drones.engine.gateIsOn() && peak (drones.play (0.1)) > 0.05f);
}

// ---- Nothing clicks, nothing blows up

void newNotesDoNotClick()
{
    for (const bool retrig : { false, true })
    {
        auto s = plain();
        s.on[retrigger] = retrig;
        s.knobs[cutoff] = 150.0f;
        s.knobs[envAmount] = 0.1f;
        s.knobs[ampRelease] = 0.4f;
        Rig rig (s);
        double click = 0.0, loud = 0.0;
        omega::tests::ClickFilter first (rate), second (rate);
        for (int go = 0; go < 24; ++go)
        {
            rig.engine.noteOn (36, 100);
            for (int i = 0; i < 14400 + 77 * go; ++i)
            {
                const double x = rig.engine.tick(), high = std::fabs (first.process (x));
                loud = std::max (loud, std::fabs (x));
                if (go > 0 && i < 960)
                    click = std::max (click, high);
            }
            rig.engine.noteOff (36);
            for (int i = 0; i < 2000; ++i)
                first.process (rig.engine.tick());
        }
        const double db = 20.0 * std::log10 (click / loud);
        std::printf ("  note over note%s: %.0f dB\n", retrig ? ", RETRIG" : "", db);
        CHECK (db < -34.0); // the sawtooth's own corner is here too
    }
}

void switchesDoNotClick()
{
    // Heard behind a dark filter, where a switch's jump would stand out.
    for (int i = 0; i < numSwitches; ++i)
    {
        if (i == record || i == poly || i == retrigger || i == repeatExternal || i == drone || i == glideAuto)
            continue;
        auto s = plain();
        s.knobs[cutoff] = 250.0f;
        s.knobs[oscBLevel] = 0.7f;
        s.knobs[lfoAmount] = 0.3f;
        s.knobs[modWheel] = 1.0f;
        s.sources[toFilter] = busWheel;
        Rig rig (s);
        rig.engine.noteOn (36, 100);
        omega::tests::ClickFilter filter (rate);
        double click = 0.0, loud = 0.0;
        for (int n = 0; n < 96000; ++n)
        {
            if (n > 20000 && n % 7001 == 0)
            {
                rig.s.on[(size_t) i] = ! rig.s.on[(size_t) i];
                rig.apply();
            }
            const double x = rig.engine.tick(), high = std::fabs (filter.process (x));
            if (n > 10000)
            {
                loud = std::max (loud, std::fabs (x));
                click = std::max (click, high);
            }
        }
        const double db = 20.0 * std::log10 (click / loud);
        if (db > -40.0)
            std::printf ("  %s: %.0f dB\n", switchSpecs[i].name, db);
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
            for (int k = 0; k < numKnobs; ++k)
                s.knobs[(size_t) k] = go % 3 == 0 ? (roll() < 0.5f ? knobSpecs[k].min : knobSpecs[k].max) : knobSpecs[k].min + roll() * (knobSpecs[k].max - knobSpecs[k].min);
            for (auto& on : s.on)
                on = roll() < 0.5f;
            for (auto& d : s.sources)
                d = (int) (roll() * 2.999f);
            s.oscAOctave = (int) (roll() * 3.999f);
            s.oscBOctave = (int) (roll() * 3.999f);
            s.bank = (int) (roll() * 2.999f);
            s.arpeggio = (int) (roll() * 2.999f);
            s.hostSync = false;
            Rig rig (s, r);
            for (int input = 0; input < numInputs; ++input)
                if (roll() < 0.3f)
                    rig.cable (input, (int) (roll() * ((float) numOutputs - 0.001f)));
            rig.engine.noteOn (20 + (int) (roll() * 100.0f), 100);
            const auto heard = rig.play (0.1);
            CHECK (std::all_of (heard.begin(), heard.end(), [] (float x) { return std::isfinite (x) && std::fabs (x) <= 1.0f; }));
        }
}

void everyKnobIsHeard()
{
    for (int k = 0; k < numKnobs; ++k)
    {
        const auto with = [k] (float value)
        {
            auto s = plain();
            s.knobs[oscBLevel] = 0.5f;
            s.knobs[noiseLevel] = 0.1f;
            s.knobs[cutoff] = 700.0f;
            s.knobs[resonance] = 0.4f;
            s.knobs[envAmount] = 0.4f;
            s.knobs[ampSustain] = 0.6f;
            s.knobs[lfoAmount] = 0.5f;
            s.knobs[filEnvAmount] = s.knobs[oscBAmount] = 0.3f;
            s.knobs[modWheel] = 0.6f;
            s.on[oscAPulse] = s.on[oscBPulse] = true;
            s.sources[toOscAFrequency] = busWheel;
            s.knobs[(size_t) k] = value;
            Rig rig (s);
            rig.engine.noteOn (48, 100);
            rig.play (0.15);
            rig.engine.noteOn (40, 100);
            auto a = rig.play (0.15);
            rig.engine.noteOff (40);
            rig.engine.noteOff (48);
            const auto b = rig.play (0.15);
            a.insert (a.end(), b.begin(), b.end());
            return a;
        };
        const auto low = with (knobSpecs[k].min), high = with (knobSpecs[k].max);
        double sum = 0.0;
        for (size_t i = 0; i < low.size(); ++i)
            sum += std::fabs (low[i] - high[i]);
        if (sum / (double) low.size() < 1.0e-3)
            std::printf ("  not heard: %s\n", knobSpecs[k].id);
        CHECK (sum / (double) low.size() > 1.0e-3);
    }
}
} // namespace

int main()
{
    for (auto* test : { synchedOscillatorIsClean, envelopeTakesItsTimes, playsInTune, keysHaveTheirPriorities, arpeggiates, remembersNotes, followsTheSong,
                        everyRouteArrives, socketsWork, newNotesDoNotClick, switchesDoNotClick, safeAtEverySetting, everyKnobIsHeard })
        test();
    std::printf (failures == 0 ? "All Pro-1 engine tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
