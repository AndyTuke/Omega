// Unit tests for the bass line machines' shared engine and sequencer, both models: JUCE-free, so a plain executable run by
// CTest. With a folder as argument it also writes a few notes and lines to listen to and to measure.

#include <Audio/BassLineEngine.h>

#include <Tests/RetriggerClick.h>
#include <Tests/TestSupport.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

namespace
{
using namespace omega::bassline;
constexpr double rate = 96000.0;
int failures = 0;

Settings plainSettings()
{
    Settings s;
    for (size_t i = 0; i < s.knobs.size(); ++i)
        s.knobs[i] = knobSpecs[i].spec.defaultValue;
    for (size_t i = 0; i < s.choices.size(); ++i)
        s.choices[i] = choiceSpecs[i].initially;
    s.choices[clockSource] = 0;
    return s;
}

struct Rig
{
    std::unique_ptr<BassLineEngine> engine;
    Settings s;
    double sampleRate;
    explicit Rig (Model m = plain, const Settings& settings = plainSettings(), double r = rate) : engine (std::make_unique<BassLineEngine> (m)), s (settings), sampleRate (r)
    {
        engine->prepare (r);
        apply();
        engine->setRunning (false, true);
    }
    void apply() { engine->setSettings (s); }
    void set (Choice c, int to) { s.choices[(size_t) c] = to; apply(); }
    void line (const char* text, bool triplets = false) // into pattern 1A of the first group
    {
        engine->sequencer().memory().patterns[0][0] = readPattern (text, triplets);
    }
    std::vector<float> play (double seconds)
    {
        std::vector<float> out ((size_t) (seconds * sampleRate));
        for (auto& x : out)
            x = engine->tick();
        return out;
    }
};

float peak (const std::vector<float>& s)
{
    float m = 0.0f;
    for (const float x : s)
        m = std::max (m, std::fabs (x));
    return m;
}
double power (const std::vector<float>& s, double hz) // of one frequency
{
    double re = 0.0, im = 0.0;
    for (size_t i = 0; i < s.size(); ++i)
    {
        const double window = 0.5 - 0.5 * std::cos (6.283185307 * (double) i / (double) s.size()), angle = 6.283185307 * hz * (double) i / rate;
        re += window * s[i] * std::cos (angle);
        im += window * s[i] * std::sin (angle);
    }
    return 4.0 * (re * re + im * im) / ((double) s.size() * (double) s.size());
}
double decibels (double p) { return 10.0 * std::log10 (std::max (p, 1.0e-15)); }
double cents (double a, double b) { return 1200.0 * std::log2 (a / b); }

// ---- The filter

void ladderRingsInTune()
{
    for (const double hz : { 1000.0, 5000.0 })
    {
        omega::DiodeLadder f;
        f.prepare (rate);
        const auto ringing = [&f, hz] (double resonance, double seconds)
        {
            f.reset();
            f.process (1.0f, hz, resonance);
            std::vector<float> out ((size_t) (seconds * rate));
            for (auto& x : out)
                x = f.process (0.0f, hz, resonance);
            return out;
        };
        const auto over = ringing (1.3, 1.0);
        int cycles = 0;
        double first = -1.0, last = 0.0;
        for (size_t i = 48000; i < over.size(); ++i)
            if (over[i - 1] <= 0.0f && over[i] > 0.0f)
            {
                last = (double) i - over[i] / (over[i] - over[i - 1]);
                first < 0.0 ? (void) (first = last) : (void) ++cycles;
            }
        const double heard = cycles * rate / (last - first);
        std::printf ("  ladder at %.0f Hz rings at %.1f\n", hz, heard);
        CHECK (std::fabs (cents (heard, hz)) < 100.0); // the feedback's capacitor turns it up a little, more so lower down
        const auto under = ringing (0.85, 1.0);
        CHECK (peak (std::vector<float> (under.end() - 4800, under.end())) < 1.0e-3f);
    }
}

// ---- The voice

void playsInTune()
{
    for (const Model m : { plain, modded })
        for (const int note : { 36, 48, 60 })
        {
            Rig rig (m);
            rig.engine->noteOn (note, 80);
            rig.play (0.05);
            CHECK (std::fabs (cents (rig.engine->hertzNow(), 440.0 * std::exp2 ((note - 69) / 12.0))) < 1.0);
        }
}

void accentIsLouderAndBrighterAndAddsUp()
{
    auto s = plainSettings();
    s.knobs[accent] = 1.0f;
    s.knobs[resonance] = 0.7f;
    const auto hit = [&s] (int velocity)
    {
        Rig rig (plain, s);
        rig.engine->noteOn (36, velocity);
        return rig.play (0.1);
    };
    const auto soft = hit (80), hard = hit (120);
    CHECK (peak (hard) > 1.3f * peak (soft));
    // Accent after accent, the filter opens a little further each time: the capacitor has not emptied.
    Rig rig (plain, s);
    rig.line ("C! C! C! C! C! C! C! C!");
    rig.engine->pressStart();
    std::vector<double> bright;
    for (int i = 0; i < 4; ++i)
    {
        const auto one = rig.play (60.0 / 125.0 / 4.0);
        double high = 0.0, all = 0.0;
        omega::tests::ClickFilter f (rate);
        for (const float x : one)
        {
            const double h = f.process (x);
            high += h * h;
            all += x * x;
        }
        bright.push_back (high / all);
    }
    std::printf ("  accents in a row, share over 2 kHz: %.4f %.4f %.4f %.4f\n", bright[0], bright[1], bright[2], bright[3]);
    CHECK (bright[1] > 1.1 * bright[0] && bright[2] > 1.1 * bright[0]);
}

void slidesTakeTheirTime()
{
    Rig rig;
    rig.engine->noteOn (36, 80);
    rig.play (0.1);
    rig.engine->noteOn (48, 80);
    rig.play (0.022);
    const double part = cents (rig.engine->hertzNow(), 65.406) / 1200.0;
    CHECK (part > 0.55 && part < 0.70); // a capacitor's 63 % after its own time
    rig.play (0.2);
    CHECK (std::fabs (cents (rig.engine->hertzNow(), 130.81)) < 2.0);
}

// ---- The pattern

struct Heard { int step; double hertz; bool accented, slid; double length; };
std::vector<Heard> listen (Rig& rig, int steps, double bpm = 125.0, int perBeat = 4)
{
    std::vector<Heard> out;
    bool before = false;
    const int perStep = (int) std::lround (rate * 60.0 / bpm / perBeat);
    double lastHertz = 0.0;
    for (int i = 0; i < steps * perStep; ++i)
    {
        rig.engine->tick();
        const bool gate = rig.engine->gateIsOn();
        const double settled = rig.engine->hertzNow();
        if (gate && ! before)
            out.push_back ({ (i + perStep / 4) / perStep, settled, rig.engine->isAccented(), false, 0.0 });
        else if (gate && i % perStep == perStep - 1 && std::fabs (cents (settled, lastHertz)) > 50.0 && ! out.empty())
            out.back().slid = true;
        if (gate && ! out.empty())
            out.back().length += 1.0 / perStep;
        if (i % perStep == perStep / 2 - 2)
            lastHertz = settled;
        before = gate;
    }
    return out;
}

void playsItsPattern()
{
    Rig rig;
    rig.line ("C . 'E! - ,G~ C C .");
    rig.engine->pressStart();
    const auto h = listen (rig, 8);
    CHECK (h.size() == 4);
    if (h.size() == 4)
    {
        CHECK (h[0].step == 0 && std::fabs (cents (h[0].hertz, 65.41)) < 3.0 && std::fabs (h[0].length - 0.5) < 0.05 && ! h[0].accented);
        CHECK (h[1].step == 2 && std::fabs (cents (h[1].hertz, 164.81)) < 3.0 && std::fabs (h[1].length - 1.5) < 0.05 && h[1].accented);
        CHECK (h[2].step == 4 && std::fabs (h[2].length - 1.5) < 0.05); // slid into the next, whose own half step ends it
        CHECK (h[3].step == 6);
    }
}

void tripletsAreThreeToABeat()
{
    Rig rig;
    rig.line ("C C C", true);
    rig.engine->pressStart();
    const auto h = listen (rig, 6, 125.0, 3);
    CHECK (h.size() >= 6 && h[5].step == 5 && std::fabs (h[4].length - 0.5) < 0.05);
}

void followsTheSong()
{
    for (const bool triplets : { false, true })
    {
        Rig rig;
        rig.s.hasHost = true;
        rig.set (clockSource, 1);
        rig.line (triplets ? "C D E F G A B c C D E F" : "C D E F G A B c C D E F G A B c", triplets);
        rig.engine->pressStart();
        const auto stepAt = [&] (double ppq)
        {
            rig.engine->setHostTransport (ppq, 120.0, true);
            rig.engine->tick();
            rig.engine->tick();
            return rig.engine->sequencer().playingStep();
        };
        rig.engine->setHostTransport (0.0, 120.0, true);
        rig.play (0.001);
        CHECK (rig.engine->sequencer().playingStep() == 0);
        CHECK (stepAt (triplets ? 5.0 + 1.0 / 3.0 + 0.01 : 5.26) == (triplets ? 4 : 5));
        CHECK (stepAt (triplets ? 2.01 : 2.01) == (triplets ? 6 : 8));
    }
}

void chainsAndTracksFollowOn()
{
    Rig rig;
    auto& m = rig.engine->sequencer().memory();
    m.patterns[0][0] = readPattern ("C C");
    m.patterns[0][1] = readPattern ("D D D");
    m.patterns[0][2] = readPattern ("E");
    rig.set (patternLast, 3);
    rig.engine->pressStart();
    std::vector<int> seen;
    const auto watch = [&] (int steps)
    {
        seen.clear();
        const int perStep = (int) std::lround (rate * 60.0 / 125.0 / 4.0);
        for (int i = 0; i < steps; ++i)
        {
            rig.engine->tick();
            seen.push_back (rig.engine->sequencer().playingPattern());
            for (int n = 1; n < perStep; ++n)
                rig.engine->tick();
        }
    };
    watch (8);
    CHECK ((seen == std::vector<int> { 0, 0, 1, 1, 1, 2, 0, 0 }));
    rig.engine->pressStart();
    rig.play (0.01);

    m.tracks[0].length = 2;
    m.tracks[0].bars[0] = { 1, 0 };
    m.tracks[0].bars[1] = { 0, 7 };
    rig.set (patternLast, 0);
    rig.set (mode, trackPlay);
    rig.engine->pressStart();
    watch (6);
    CHECK ((seen == std::vector<int> { 1, 1, 1, 0, 0, 1 }));

    // A new pattern waits for the one that plays to end.
    rig.engine->pressStart();
    rig.play (0.01);
    rig.set (mode, patternPlay);
    rig.set (pattern, 1);
    rig.engine->pressStart();
    watch (1);
    rig.set (pattern, 2);
    watch (3);
    CHECK ((seen == std::vector<int> { 1, 1, 2 }));
}

void patternsAreWritten()
{
    Rig rig;
    rig.set (mode, patternWrite);
    rig.set (pattern, 9);
    auto& q = rig.engine->sequencer();
    const auto press = [&] (std::initializer_list<int> keysPressed)
    {
        for (const int k : keysPressed)
        {
            rig.engine->press (k);
            rig.engine->release (k);
            rig.engine->tick();
        }
    };
    press ({ keyClear, keyFunction, keyDown, keyDown, keyDown, keyDown, keyFunction }); // four steps
    CHECK (q.memory().patterns[0][9].steps() == 4 && ! (q.lights (true) & (1u << lightPitch)));
    press ({ keyPitch, 0, 4, keyUp, 7, keyAccent, keySlide });
    press ({ keyTime, keyDown, keyDown, keyUp, keyDown });
    CHECK (q.memory().patterns[0][9].times[2] == Time::tie && (q.lights (true) & (1u << lightNormal)));
    const auto& p = q.memory().patterns[0][9];
    CHECK (p.notes[0].key == 0 && p.notes[1].key == 4 && p.notes[1].octave == 2 && p.notes[2].key == 7 && p.notes[2].accent && p.notes[2].slide);
    CHECK (p.noteAt (3) == 2 && p.noteAt (2) == 1);
    // Back to a note, and change it.
    press ({ keyPitch, keyWrite, keyWrite, keyBack, 9 });
    CHECK (p.notes[1].key == 9 && p.notes[0].key == 0);
    press ({ keyFunction, keyFunction, 8, keyFunction }); // copied, and pasted into another
    rig.set (pattern, 10);
    press ({ keyFunction, 10, keyFunction });
    CHECK (q.memory().patterns[0][10].notes == p.notes);

    // A key while a pattern plays moves it, once PITCH MODE is pressed.
    rig.set (mode, patternPlay);
    rig.line ("C C");
    rig.set (pattern, 0);
    press ({ keyPitch, 5 });
    rig.engine->pressStart();
    rig.play (0.01);
    CHECK (std::fabs (cents (rig.engine->hertzNow(), 87.31)) < 3.0);

    // Another pattern plays as it was written.
    q.memory().patterns[0][1] = readPattern ("C C");
    rig.set (pattern, 1);
    rig.play (0.25);
    CHECK (std::fabs (cents (rig.engine->hertzNow(), 65.41)) < 3.0);
}

// Another group comes in when the pattern that plays has ended, never in the middle of it.
void anotherGroupWaits()
{
    Rig rig;
    auto& m = rig.engine->sequencer().memory();
    m.patterns[0][0] = readPattern ("C C C C");
    m.patterns[2][0] = readPattern ("G G G G");
    rig.engine->pressStart();
    rig.play (0.13); // in the second step of four, each 0.12 s
    rig.set (group, 4);
    rig.play (0.25);
    CHECK (std::fabs (cents (rig.engine->hertzNow(), 65.41)) < 3.0);
    rig.play (0.17);
    CHECK (std::fabs (cents (rig.engine->hertzNow(), 98.0)) < 3.0);
}

// Stepping through a track changes only what is chosen; it plays from a bar asked for, and goes back to its sign.
void tracksAreCheckedAndPlayedFromABar()
{
    Rig rig;
    auto& q = rig.engine->sequencer();
    auto& m = q.memory();
    for (int i = 0; i < 6; ++i)
        m.patterns[0][(size_t) i] = readPattern ("C C");
    auto& t = m.tracks[0];
    t.length = 4;
    for (int i = 0; i < 4; ++i)
        t.bars[(size_t) i] = { (std::uint8_t) i, (std::uint8_t) (i == 2 ? 5 : 0) };
    const auto press = [&] (std::initializer_list<int> pressed) { for (const int k : pressed) { rig.engine->press (k); rig.engine->release (k); rig.engine->tick(); } };
    rig.set (pattern, 5);
    rig.set (mode, trackWrite);
    const auto before = t.bars;
    rig.engine->pressStart();
    rig.play (0.01);
    CHECK (q.playingPattern() == 0);
    press ({ keyWrite });
    rig.play (0.25);
    CHECK (q.playingPattern() == 1 && q.barToWrite() == 1);
    press ({ keyWrite, keyWrite, keyWrite, keyWrite }); // round to the first, and one on
    CHECK (t.bars == before && t.size() == 4 && q.barToWrite() == 1);
    press ({ 9, keyWrite }); // the chosen pattern pressed again: this bar is it now
    CHECK (t.bars[1].pattern == 5 && t.bars[2] == before[2] && t.size() == 4);
    press ({ keyPitch, 7, keyWrite }); // the third only in another key
    CHECK (t.bars[2].pattern == 2 && t.bars[2].transpose == 7 && t.size() == 4);
    press ({ keyBack, keyBack, keyFunction, 2, keyFunction, keyBack }); // the sign on, off, and on the second bar
    CHECK (m.signs[0] == 2);
    press ({ keyFunction, keyBack });
    CHECK ((q.lights (true) >> whiteKeys[1] & 1u) == 1 && (q.lights (false) >> whiteKeys[1] & 1u) == 0);
    rig.engine->pressStart();
    rig.play (0.01);

    rig.set (mode, trackPlay);
    press ({ keyFunction, 5, keyFunction }); // from bar 4 (F is 4)
    CHECK (q.playingBar() == 3);
    rig.engine->pressStart();
    rig.play (0.05);
    CHECK (q.playingBar() == 3);
    press ({ keyWrite }); // D.S.
    CHECK (q.playingBar() == 3);
    rig.play (0.24);
    CHECK (q.playingBar() == 1);
    rig.play (0.24);
    CHECK (q.playingBar() == 2);
    press ({ keyClear });
    CHECK (q.playingBar() == 0);

    // Bar 131: 100 and 3 stay on, 1 flashes.
    rig.engine->pressStart();
    rig.play (0.01);
    t.length = 140;
    press ({ keyFunction, keyAccent, whiteKeys[2], whiteKeys[0] });
    const std::uint32_t steady = 1u << lightAccent | 1u << whiteKeys[2];
    CHECK (q.playingBar() == 130 && (q.lights (false) & steady) == steady && ! (q.lights (false) & 1u) && (q.lights (true) & 1u));
}

void tracksAreWritten()
{
    Rig rig;
    rig.set (group, 2); // track 3, which plays group II
    rig.set (mode, trackWrite);
    auto& q = rig.engine->sequencer();
    const auto press = [&] (int k) { rig.engine->press (k); rig.engine->release (k); rig.engine->tick(); };
    press (keyClear);
    rig.engine->pressStart();
    rig.play (0.01);
    for (const int p : { 1, 3, 0 })
    {
        rig.set (pattern, p);
        if (p == 0)
            press (keyClear); // the last one
        press (keyWrite);
    }
    const auto& t = q.memory().tracks[2];
    CHECK (t.size() == 3 && t.bars[0].pattern == 1 && t.bars[1].pattern == 3 && t.bars[2].pattern == 0);
    press (keyFunction); press (2); press (1); // the second taken out
    CHECK (t.size() == 2 && t.bars[1].pattern == 0);
    rig.set (pattern, 7);
    press (3); // and another put in its place
    CHECK (t.size() == 3 && t.bars[1].pattern == 7 && t.bars[2].pattern == 0);

    // A bar moved to another key: the key is the bar's own, and does not stay on for the rest.
    Rig other;
    other.set (group, 2);
    other.set (mode, trackWrite);
    auto& w = other.engine->sequencer();
    w.transposeTo (5);
    for (int i = 0; i < 2; ++i)
    {
        other.engine->press (keyWrite);
        other.engine->release (keyWrite);
        other.engine->tick();
    }
    const auto& bars = w.memory().tracks[2].bars;
    CHECK (bars[0].transpose == 5 && bars[1].transpose == 0);
}

void timingIsTappedIn()
{
    Rig rig;
    rig.set (mode, patternWrite);
    rig.line ("C C C C C C C C");
    rig.engine->pressStart();
    rig.play (0.01);
    rig.engine->press (keyClear);
    CHECK (rig.engine->sequencer().isTapping());
    const double stepSeconds = 60.0 / 125.0 / 4.0;
    rig.play (2 * stepSeconds);
    rig.engine->press (keyWrite);
    rig.play (stepSeconds); // held into the next
    rig.engine->release (keyWrite);
    rig.play (0.01);
    const auto& times = rig.engine->sequencer().memory().patterns[0][0].times;
    CHECK (times[1] == Time::rest && times[2] == Time::note && times[3] == Time::tie && times[4] == Time::rest);
}

void socketsWork()
{
    // GATE IN and CV IN play the voice of the modded one; FILTER IN is heard through both.
    for (const Model m : { plain, modded })
    {
        Rig rig (m);
        auto& bay = rig.engine->patchBay();
        const int source = omega::PatchBay::sourceOfOutput (m == plain ? 0 : 2);
        CHECK (bay.numInputs() == (m == plain ? 2 : 8));
        rig.engine->noteOn (60, 80);
        rig.play (0.05);
        CHECK (std::fabs (bay.readOutput (m == plain ? 0 : 2) - 2.0f) < 0.01f && bay.readOutput (1) > 4.0f);
        (void) source;
    }
}

// ---- Nothing clicks, nothing blows up

void newNotesDoNotClick()
{
    for (const Model m : { plain, modded })
        for (const int velocity : { 80, 120 })
        {
            auto s = plainSettings();
            s.knobs[cutoff] = 0.0f;
            s.knobs[envelope] = 0.0f;
            s.knobs[resonance] = 0.0f;
            s.knobs[accent] = 0.5f;
            Rig rig (m, s);
            double click = 0.0, loud = 0.0;
            omega::tests::ClickFilter f (rate);
            for (int go = 0; go < 24; ++go)
            {
                rig.engine->noteOn (36, velocity);
                for (int i = 0; i < 9600 + 77 * go; ++i)
                {
                    const double x = rig.engine->tick(), high = std::fabs (f.process (x));
                    loud = std::max (loud, std::fabs (x));
                    if (go > 0 && i < 960)
                        click = std::max (click, high);
                }
                rig.engine->noteOff (36);
                for (int i = 0; i < 300; ++i)
                    f.process (rig.engine->tick());
            }
            const double db = 20.0 * std::log10 (click / loud);
            std::printf ("  note over note, %s%s: %.0f dB\n", m == plain ? "plain" : "modded", velocity > 100 ? ", accented" : "", db);
            CHECK (db < -34.0);
        }
}

void switchesDoNotClick()
{
    for (const int c : { (int) waveform, (int) distortionOn, (int) subOn, (int) subLevel, (int) accentSweep, (int) sweepSpeed, (int) muffler })
    {
        const Model m = choiceSpecs[c].where == inPlain ? plain : modded;
        auto s = plainSettings();
        s.knobs[cutoff] = 0.05f;
        s.knobs[envelope] = 0.0f;
        s.knobs[resonance] = 0.2f;
        s.knobs[distortion] = 0.0f;
        s.knobs[tone] = 0.0f;
        s.knobs[decay] = 1.0f;
        Rig rig (m, s);
        rig.engine->noteOn (36, 80);
        omega::tests::ClickFilter f (rate);
        double click = 0.0, loud = 0.0;
        for (int n = 0; n < 96000; ++n)
        {
            if (n > 20000 && n % 7001 == 0)
                rig.set ((Choice) c, (rig.s.choices[(size_t) c] + 1) % choiceSpecs[c].count);
            const double x = rig.engine->tick(), high = std::fabs (f.process (x));
            if (n > 10000)
            {
                loud = std::max (loud, std::fabs (x));
                click = std::max (click, high);
            }
        }
        const double db = 20.0 * std::log10 (click / loud);
        if (db > -40.0)
            std::printf ("  %s: %.0f dB\n", choiceSpecs[c].name, db);
        CHECK (db < -30.0);
    }
}

void safeAtEverySetting()
{
    std::uint32_t dice = 0x4321;
    const auto roll = [&] { dice = dice * 1664525u + 1013904223u; return (float) (dice >> 8) / 16777216.0f; };
    for (const double r : { 16000.0, 88200.0, 192000.0 })
        for (int go = 0; go < 60; ++go)
        {
            Rig rig (go % 2 == 0 ? plain : modded, plainSettings(), r);
            const auto shuffle = [&]
            {
                for (int k = 0; k < numKnobs; ++k)
                    rig.s.knobs[(size_t) k] = go % 3 == 0 ? (roll() < 0.5f ? knobSpecs[k].spec.min : knobSpecs[k].spec.max)
                                                          : knobSpecs[k].spec.min + roll() * (knobSpecs[k].spec.max - knobSpecs[k].spec.min);
                for (int c = 0; c < numChoices; ++c)
                    rig.s.choices[(size_t) c] = (int) (roll() * ((float) choiceSpecs[c].count - 0.001f));
                rig.s.choices[clockSource] = 0;
                rig.apply();
            };
            shuffle();
            rig.engine->pressStart();
            for (int part = 0; part < 4; ++part)
            {
                for (int i = 0; i < 12; ++i)
                    rig.engine->press ((int) (roll() * ((float) numPanelKeys - 0.001f)));
                const auto heard = rig.play (0.05);
                CHECK (std::all_of (heard.begin(), heard.end(), [] (float x) { return std::isfinite (x) && std::fabs (x) <= 1.0f; }));
                (void) rig.engine->sequencer().lights (true);
                shuffle();
            }
        }
}

void everyKnobIsHeard()
{
    for (const Model m : { plain, modded })
        for (int k = 0; k < numKnobs; ++k)
        {
            if (! has (m, knobSpecs[k].where))
                continue;
            const auto with = [k, m] (float value)
            {
                auto s = plainSettings();
                s.choices[distortionOn] = 1;
                s.knobs[(size_t) k] = value;
                Rig rig (m, s);
                rig.line ("C C~ 'C! ,G . C! C C");
                rig.engine->pressStart();
                return rig.play (0.8);
            };
            const auto low = with (knobSpecs[k].spec.min), high = with (knobSpecs[k].spec.max);
            double sum = 0.0;
            for (size_t i = 0; i < low.size(); ++i)
                sum += std::fabs (low[i] - high[i]);
            if (sum / (double) low.size() < 1.0e-3)
                std::printf ("  not heard: %s\n", knobSpecs[k].spec.id);
            CHECK (sum / (double) low.size() > 1.0e-3);
        }
}

// 48 kHz mono, 32-bit float.
void writeSound (const std::string& path, const std::vector<float>& sound)
{
    std::ofstream f (path, std::ios::binary);
    const auto word = [&f] (std::uint32_t v, int bytes) { f.write (reinterpret_cast<const char*> (&v), bytes); };
    const auto frames = (std::uint32_t) (sound.size() / 2);
    f.write ("RIFF", 4); word (36 + frames * 4, 4); f.write ("WAVEfmt ", 8); word (16, 4); word (3, 2); word (1, 2); word (48000, 4); word (48000 * 4, 4); word (4, 2); word (32, 2);
    f.write ("data", 4); word (frames * 4, 4);
    for (size_t i = 0; i + 1 < sound.size(); i += 2)
    {
        const float v = 0.5f * (sound[i] + sound[i + 1]);
        f.write (reinterpret_cast<const char*> (&v), 4);
    }
}

void renderSome (const std::string& folder)
{
    for (const int wave : { (int) waveSaw, (int) waveSquare })
        for (const float res : { 0.0f, 0.5f, 1.0f })
        {
            auto s = plainSettings();
            s.choices[waveform] = wave;
            s.knobs[resonance] = res;
            Rig rig (plain, s);
            rig.engine->sequencer().memory() = startingMemory();
            rig.engine->pressStart();
            writeSound (folder + "/line-" + (wave == waveSaw ? "saw" : "square") + std::to_string ((int) (res * 10)) + ".wav", rig.play (4.0));
        }
}
} // namespace

int main (int count, char** arguments)
{
    if (count > 1)
        renderSome (arguments[1]);
    for (auto* test : { ladderRingsInTune, playsInTune, accentIsLouderAndBrighterAndAddsUp, slidesTakeTheirTime, playsItsPattern, tripletsAreThreeToABeat, followsTheSong,
                        chainsAndTracksFollowOn, patternsAreWritten, anotherGroupWaits, tracksAreCheckedAndPlayedFromABar, tracksAreWritten, timingIsTappedIn, socketsWork, newNotesDoNotClick, switchesDoNotClick, safeAtEverySetting, everyKnobIsHeard })
        test();
    std::printf (failures == 0 ? "All bass line engine tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
