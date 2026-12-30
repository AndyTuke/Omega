// Unit tests for the Grind's engine: its oscillator, sequencer, arpeggiator and patch bay. JUCE-free, run by CTest.

#include "Audio/GrindEngine.h"

#include <Tests/RetriggerClick.h>
#include <Tests/TestSupport.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <vector>

namespace
{
using namespace omega::grind;
constexpr double rate = 96000.0;
int failures = 0;

// Stopped, a plain wave through an open filter, so that a test hears what it changes.
Settings plain()
{
    Settings s;
    for (size_t i = 0; i < s.knobs.size(); ++i)
        s.knobs[i] = knobSpecs[i].defaultValue;
    for (size_t i = 0; i < s.choices.size(); ++i)
        s.choices[i] = choiceSpecs[i].initially;
    s.knobs[cutoff] = 20000.0f;
    s.knobs[resonance] = 0.0f;
    s.knobs[sustain] = 1.0f;
    s.knobs[decay] = 0.05f;
    s.choices[stepMode] = 0;
    s.hostSync = false;
    return s;
}

struct Rig
{
    GrindEngine engine;
    Settings s;
    double sampleRate;
    explicit Rig (const Settings& settings = plain(), double r = rate) : s (settings), sampleRate (r)
    {
        engine.prepare (r);
        engine.setRunning (false, true);
        apply();
    }
    void apply() { engine.setSettings (s); }
    void set (Choice c, int to) { s.choices[(size_t) c] = to; apply(); }
    void cable (int input, int output) { engine.patchBay().setCable (input, output < 0 ? 0 : omega::PatchBay::sourceOfOutput (output) + 1); engine.patchBay().resolveIfChanged(); }
    void outside (int input, float volts) { engine.patchBay().setExternal (input, 1); engine.patchBay().resolveIfChanged(); engine.patchBay().writeExternal (input, volts); }
    void on (int note, int velocity = 90) { engine.noteOn (note, velocity); }
    void off (int note) { engine.noteOff (note); }
    float out (int output) const { return engine.patchBay().readOutput (output); }
    std::vector<float> play (double seconds, int output = -1)
    {
        std::vector<float> made ((size_t) (seconds * sampleRate));
        for (auto& x : made)
        {
            x = engine.tick();
            if (output >= 0)
                x = out (output);
        }
        return made;
    }
    void key (int k) { s.keys = 1u << k; apply(); play (0.002); s.keys = 0; apply(); play (0.002); }
    void shifted (int k) { s.shift = true; key (k); s.shift = false; apply(); }
    const omega::NotePattern& pattern() const { return engine.memory().patterns[(size_t) s.pattern]; }
    void setPattern (std::vector<omega::NoteStep> steps)
    {
        auto memory = engine.memory();
        auto& p = memory.patterns[(size_t) s.pattern];
        p = {};
        p.length = (std::uint8_t) steps.size();
        std::copy (steps.begin(), steps.end(), p.steps.begin());
        engine.setMemory (memory);
    }
    // The notes at each rise of the gate, and the samples where it rose.
    struct Played { std::vector<int> notes; std::vector<int> at, held; };
    Played listen (double seconds)
    {
        Played p;
        bool was = false;
        for (int i = 0; i < (int) (seconds * sampleRate); ++i)
        {
            engine.tick();
            const bool is = out (outGate) > 2.5f;
            if (is && ! was)
            {
                p.notes.push_back ((int) std::lround (out (outKb) * 12.0f) + 36);
                p.at.push_back (i);
                p.held.push_back (0);
            }
            if (is && ! p.held.empty())
                ++p.held.back();
            was = is;
        }
        return p;
    }
};

omega::NoteStep step (int note, int gate = 4, int ratchet = 1, bool rest = false)
{
    omega::NoteStep s;
    s.note = (std::uint8_t) note;
    s.gateLength = (std::uint8_t) gate;
    s.ratchet = (std::uint8_t) ratchet;
    s.rest = rest ? 1 : 0;
    return s;
}
float peak (const std::vector<float>& s)
{
    float m = 0.0f;
    for (const float x : s)
        m = std::max (m, std::fabs (x));
    return m;
}
double rms (const std::vector<float>& s)
{
    double sum = 0.0;
    for (const float x : s)
        sum += (double) x * x;
    return std::sqrt (sum / (double) std::max<size_t> (1, s.size()));
}
double keyHz (double note) { return 440.0 * std::exp2 ((note - 69.0) / 12.0); }
// The pitch near one expected, from where the wave is most like itself a period later, in cents off it.
double centsOff (const std::vector<float>& s, double hz, double r = rate)
{
    const int cycles = 8, from = 0, count = (int) s.size() / 2;
    double best = -1.0, bestLag = 0.0;
    std::vector<double> like;
    const int low = (int) (cycles * r / hz * 0.97), high = (int) (cycles * r / hz * 1.03);
    for (int lag = low; lag <= high; ++lag)
    {
        double sum = 0.0;
        for (int i = from; i < count; ++i)
            sum += (double) s[(size_t) i] * s[(size_t) (i + lag)];
        like.push_back (sum);
        if (sum > best)
        {
            best = sum;
            bestLag = lag;
        }
    }
    return 1200.0 * std::log2 (cycles * r / hz / bestLag);
}

void everyModelIsHeard()
{
    for (int m = 0; m < numModels; ++m)
    {
        Rig rig;
        rig.set (Choice::model, m);
        rig.on (isStruck (m) && m >= fmDrum && m <= toms ? 36 : 60);
        const auto one = rig.play (0.5, outOsc1);
        const auto two = rig.play (0.1, outOsc2);
        CHECK (rig.engine.modelPlaying() == m);
        CHECK (rms (one) > 0.08 && peak (one) < 7.0f && peak (two) < 7.0f);
        if (rms (one) <= 0.08)
            std::printf ("  model %d: %.3f V\n", m, rms (one));
    }
}

void playsInTune()
{
    // The models whose pitch is plain, and at three sample rates.
    for (const double r : { 88200.0, 96000.0, 192000.0 })
        for (const int m : { (int) virtualAnalog, (int) waveshaping, (int) additive, (int) wavetable, (int) resonantAnalog, (int) waveTerrain })
            for (const int note : { 48, 69, 81 })
            {
                Rig rig (plain(), r);
                rig.set (Choice::model, m);
                if (m == virtualAnalog)
                {
                    rig.s.knobs[harmonics] = 0.5f; // both of its waves in unison
                    rig.apply();
                }
                rig.on (note);
                rig.play (0.1);
                const double off = centsOff (rig.play (0.3, outOsc1), keyHz (note), r);
                CHECK (std::fabs (off) < 6.0);
                if (std::fabs (off) >= 6.0)
                    std::printf ("  model %d note %d at %.0f: %.1f cents\n", m, note, r, off);
            }

    Rig rig;
    rig.set (Choice::model, additive);
    rig.set (range, 4); // two octaves over the usual
    rig.on (45);
    rig.play (0.1);
    CHECK (std::fabs (centsOff (rig.play (0.3, outOsc1), keyHz (69))) < 6.0);
    rig.outside (inVOct, 1.0f); // a volt on the pitch socket: note 48 whatever the key
    rig.play (0.1);
    CHECK (std::fabs (centsOff (rig.play (0.3, outOsc1), keyHz (72))) < 6.0);
}

void loudAlikeAtEveryRate()
{
    for (const int m : { (int) virtualAnalog, (int) grains, (int) noiseFilter, (int) superSaw, (int) toms, (int) cowbell, (int) fmDrum })
    {
        double levels[3];
        int i = 0;
        for (const double r : { 88200.0, 96000.0, 192000.0 })
        {
            Rig rig (plain(), r);
            rig.set (Choice::model, m);
            rig.on (48);
            levels[i++] = 20.0 * std::log10 (rms (rig.play (0.5)) + 1.0e-9);
        }
        CHECK (std::fabs (levels[0] - levels[1]) < 0.7 && std::fabs (levels[2] - levels[1]) < 0.7);
    }
}

void sequencerPlays()
{
    Rig rig;
    rig.setPattern ({ step (36), step (48, 2), step (40, 8), step (40, 4), step (41, 4, 2), step (50, 4, 1, true) });
    rig.engine.setRunning (true, true);
    auto p = rig.listen (1.5);
    CHECK (p.notes.size() >= 10);
    if (p.notes.size() < 10)
        return;
    const std::vector<int> wanted { 36, 48, 40, 41, 41, 36 }; // the third is tied to the fourth, the fifth plays twice, the sixth rests
    CHECK (std::equal (wanted.begin(), wanted.end(), p.notes.begin()));
    const double stepLength = rate / 8.0; // sixteenths at 120
    CHECK (std::fabs (p.at[1] - p.at[0] - stepLength) < 4.0);
    CHECK (std::fabs (p.held[1] - stepLength / 4.0) < 40.0);
    CHECK (std::fabs (p.held[2] - stepLength * 1.5) < 40.0);

    rig.engine.setRunning (false, true);
    rig.set (reverse, 1);
    rig.engine.press (PanelButton::reset);
    rig.play (0.2);
    rig.engine.setRunning (true, true);
    p = rig.listen (1.0);
    CHECK (p.notes.size() >= 5 && p.notes[0] == 41 && p.notes[2] == 40 && p.notes.back() != 50);

    rig.set (mute, 1);
    CHECK (rig.listen (0.5).notes.size() <= 1);
}

void stoppedForLongItStartsClean()
{
    Rig rig;
    rig.setPattern ({ step (36, 4), step (38, 4) });
    rig.engine.setRunning (true, true);
    rig.play (1.0);
    rig.engine.setRunning (false, true);
    rig.play (5.0);
    rig.engine.setRunning (true, true);
    const auto p = rig.listen (1.0);
    CHECK (p.held.size() >= 6);
    for (size_t i = 0; i + 1 < p.held.size(); ++i)
        CHECK (std::fabs (p.held[i] - rate / 16.0) < 60.0); // the silence was not taken for a slow tempo
}

void swings()
{
    Rig rig;
    rig.setPattern ({ step (36), step (37) });
    rig.s.knobs[swing] = 0.5f;
    rig.apply();
    rig.engine.setRunning (true, true);
    rig.play (0.6);
    const auto p = rig.listen (1.0);
    double late[2] {};
    for (size_t i = 1; i + 1 < p.at.size(); ++i)
        late[p.notes[i] - 36] = p.at[i] - p.at[i - 1];
    CHECK (std::fabs (late[1] / late[0] - 1.25 / 0.75) < 0.02);
}

void followsTheSong()
{
    Rig rig;
    rig.setPattern ({ step (36), step (37), step (38), step (39) });
    rig.s.hostSync = true;
    rig.apply();
    rig.engine.setRunning (true, true);
    double ppq = 4.5; // the song starts there: the third step
    std::vector<int> notes;
    bool was = false;
    for (int block = 0; block < 400; ++block)
    {
        rig.apply();
        rig.engine.setHostTransport (ppq, 120.0, true);
        for (int i = 0; i < 256; ++i)
        {
            rig.engine.tick();
            const bool is = rig.out (outGate) > 2.5f;
            if (is && ! was)
                notes.push_back ((int) std::lround (rig.out (outKb) * 12.0f) + 36);
            was = is;
        }
        ppq += 256.0 * 2.0 / rate;
    }
    CHECK (notes.size() >= 8 && notes[0] == 38 && notes[1] == 39 && notes[2] == 36);
}

void tempoSocketTakesPulses()
{
    const auto stepsIn = [] (int type, int everySamples, double seconds)
    {
        Rig rig;
        rig.setPattern ({ step (36), step (37), step (38), step (39), step (40), step (41), step (42), step (43) });
        rig.set (tempoInput, type);
        rig.outside (inTempo, 0.0f);
        rig.engine.setRunning (true, true);
        std::vector<int> seen;
        bool was = false;
        for (int i = 0; i < (int) (seconds * rate); ++i)
        {
            rig.engine.patchBay().writeExternal (inTempo, i % everySamples < everySamples / 2 ? 5.0f : 0.0f);
            rig.engine.tick();
            const bool is = rig.out (outGate) > 2.5f;
            if (is && ! was)
                seen.push_back ((int) std::lround (rig.out (outKb) * 12.0f) + 36);
            was = is;
        }
        return (int) seen.size();
    };
    CHECK (stepsIn (tempoStep, 9600, 1.0) == 10);
    CHECK (std::abs (stepsIn (tempo2, 24000, 2.0) - 15) <= 1); // two pulses a beat at 120: sixteenths between them
    CHECK (std::abs (stepsIn (tempo24, 2000, 2.0) - 16) <= 1);
    CHECK (std::abs (stepsIn (tempo48, 1000, 2.0) - 16) <= 1);

    Rig rig; // as a control voltage, a volt doubles the tempo
    rig.setPattern ({ step (36), step (37) });
    rig.set (tempoInput, tempoCv);
    rig.outside (inTempo, 1.0f);
    rig.engine.setRunning (true, true);
    rig.play (0.5);
    CHECK (std::abs ((int) rig.listen (1.0).notes.size() - 16) <= 1);
}

void arpeggiates()
{
    const auto notesOf = [] (int order, bool swung = false)
    {
        Rig rig;
        rig.set (arpMode, arpOn);
        rig.set (arpOrder, order);
        rig.s.knobs[swing] = swung ? 0.5f : 0.0f;
        rig.apply();
        rig.on (64); rig.on (60); rig.on (67);
        return rig.listen (0.9).notes;
    };
    using Notes = std::vector<int>;
    const auto starts = [] (const Notes& n, Notes wanted) { return n.size() >= wanted.size() && std::equal (wanted.begin(), wanted.end(), n.begin()); };
    CHECK (starts (notesOf (0), { 60, 64, 67, 60 }));
    CHECK (starts (notesOf (1), { 67, 64, 60, 67 }));
    CHECK (starts (notesOf (2), { 67, 64, 60, 64, 67 }));
    CHECK (starts (notesOf (4), { 60, 64, 67, 72, 76, 79, 60 }));
    CHECK (starts (notesOf (5), { 79, 76, 72, 67, 64, 60, 79 }));
    CHECK (starts (notesOf (6), { 48, 52, 55, 60, 64, 67, 48 }));
    CHECK (starts (notesOf (7), { 67, 64, 60, 55, 52, 48, 67 }));
    CHECK (starts (notesOf (0, true), { 60, 64, 67, 60 }));
    for (const int n : notesOf (3))
        CHECK (n == 60 || n == 64 || n == 67);

    Rig rig;
    rig.set (arpMode, arpOn);
    rig.on (60);
    rig.play (0.3);
    rig.off (60);
    rig.play (0.1);
    CHECK (rig.listen (0.5).notes.empty());
    rig.set (arpMode, arpHold);
    rig.on (60); rig.on (65); rig.off (60); rig.off (65);
    CHECK (rig.listen (0.5).notes.size() >= 4);
    rig.on (72); rig.off (72); // a new hand replaces the held one
    for (const int n : rig.listen (0.5).notes)
        CHECK (n == 72);
    rig.set (arpMode, arpOff);
    rig.play (0.1);
    CHECK (rig.listen (0.5).notes.empty());
}

void panelEditsThePattern()
{
    Rig rig;
    rig.setPattern (std::vector<omega::NoteStep> (8, step (40)));
    rig.set (stepMode, 1);
    rig.key (4); // E: the third white key, so step 3
    CHECK (rig.pattern().steps[2].rest == 1);
    rig.key (4);
    CHECK (rig.pattern().steps[2].rest == 0);
    rig.key (1); // a black key is no step
    CHECK (rig.pattern().steps[0].rest == 0 && rig.pattern().steps[1].rest == 0);

    rig.shifted (2); // step 2, to edit
    CHECK (rig.engine.panel().editStep == 1);
    rig.key (7);
    CHECK (rig.pattern().steps[1].note == 12 * 4 + 7);
    rig.on (71); // or from MIDI
    rig.off (71);
    CHECK (rig.pattern().steps[1].note == 71);
    for (const auto b : { PanelButton::gateUp, PanelButton::gateUp, PanelButton::ratchetUp, PanelButton::glide, PanelButton::reset, PanelButton::hold })
        rig.engine.press (b);
    const auto& s = rig.pattern().steps[1];
    CHECK (s.gateLength == 6 && s.ratchet == 2 && s.glide == 1 && s.accent == 1 && s.rest == 1);
    rig.engine.press (PanelButton::right);
    CHECK (rig.engine.panel().editStep == 2);
    rig.engine.press (PanelButton::page);
    CHECK (rig.engine.panel().editStep == -1 && rig.engine.panel().page == 1);
    rig.engine.press (PanelButton::setEnd);
    rig.key (0);
    CHECK (rig.pattern().length == 9);

    rig.s.shift = true;
    rig.apply();
    rig.engine.press (PanelButton::reset); // SHIFT: accent all
    CHECK (rig.pattern().steps[0].accent == 1 && rig.pattern().steps[8].accent == 1);
    rig.s.shift = false;
    rig.apply();
    rig.engine.press (PanelButton::clear);
    CHECK (rig.pattern().length == 8 && rig.pattern().steps[0].accent == 0);

    rig.s.pattern = 63; // another pattern, by itself
    rig.apply();
    rig.key (0);
    CHECK (rig.pattern().steps[8].rest == 1 && rig.engine.memory().selected == 63);
}

void records()
{
    Rig rig;
    rig.setPattern (std::vector<omega::NoteStep> (4, step (40)));
    rig.engine.press (PanelButton::record);
    rig.on (50);
    rig.play (0.01);
    CHECK (rig.out (outGate) > 2.5f && std::lround (rig.out (outKb) * 12.0f) + 36 == 50); // heard as it is written
    rig.off (50);
    rig.play (0.01);
    CHECK (rig.out (outGate) < 0.5f);
    rig.engine.press (PanelButton::hold); // a rest
    rig.on (52); rig.off (52);
    CHECK (rig.pattern().steps[0].note == 50 && rig.pattern().steps[1].rest == 1 && rig.pattern().steps[2].note == 52);
    rig.on (53); rig.off (53);
    rig.on (55); rig.off (55); // round to the first again
    CHECK (rig.pattern().steps[3].note == 53 && rig.pattern().steps[0].note == 55);
    rig.engine.press (PanelButton::record);
    rig.on (57);
    CHECK (rig.pattern().steps[1].note == 40);
}

// The low-pass gate's own knobs: a longer decay rings longer, and a darker colour loses its brightness on the way.
void gateHasItsColourAndDecay()
{
    const auto tail = [] (float colour, float decay)
    {
        Rig rig;
        rig.set (vcaMode, vcaGate);
        rig.s.knobs[gateColour] = colour;
        rig.s.knobs[gateDecay] = decay;
        rig.s.knobs[cutoff] = 18000.0f;
        rig.apply();
        rig.play (0.2);
        rig.on (48);
        rig.play (0.2);
        rig.off (48);
        rig.play (0.1);
        const auto x = rig.play (0.2);
        double level = 0.0, bright = 0.0;
        for (size_t i = 1; i < x.size(); ++i)
        {
            level += (double) (x[i] * x[i]);
            bright += (double) ((x[i] - x[i - 1]) * (x[i] - x[i - 1]));
        }
        return std::pair { level, bright / std::max (level, 1.0e-12) };
    };
    CHECK (tail (0.5f, 0.9f).first > 4.0 * tail (0.5f, 0.2f).first);
    CHECK (tail (1.0f, 0.7f).second > 2.0 * tail (0.0f, 0.7f).second);
}

void keyboardPlays()
{
    Rig rig;
    rig.set (octave, 4);
    rig.s.keys = 1u << 4;
    rig.apply();
    rig.play (0.01);
    CHECK (rig.out (outGate) > 2.5f && std::lround (rig.out (outKb) * 12.0f) + 36 == 64);
    rig.set (octave, 1); // the key goes up after the octave has changed
    rig.s.keys = 0;
    rig.apply();
    rig.play (0.01);
    CHECK (rig.out (outGate) < 1.0f);
    rig.on (60); rig.on (64); rig.off (64);
    rig.play (0.05);
    CHECK (std::fabs (rig.out (outKb) - 2.0f) < 0.05f); // back to the key still down
    rig.engine.allNotesOff();
    rig.play (0.01);
    CHECK (rig.out (outGate) < 1.0f);
}

void struckSoundsTakeEveryKey()
{
    Rig rig;
    rig.set (Choice::model, bassDrum);
    rig.on (36);
    rig.play (1.5);
    const double rested = rms (rig.play (0.1, outOsc1));
    rig.on (38); // over one still held
    CHECK (rms (rig.play (0.1, outOsc1)) > 10.0 * rested + 0.1);
}

void socketsWork()
{
    Rig rig;
    rig.play (0.05);
    CHECK (std::fabs (rig.out (outMix)) < 0.01f);
    rig.s.knobs[vcMix] = 1.0f;
    rig.apply();
    rig.play (0.1);
    CHECK (std::fabs (rig.out (outMix) - 5.0f) < 0.05f);
    rig.outside (inMix2, 2.0f);
    rig.play (0.01);
    CHECK (std::fabs (rig.out (outMix) - 2.0f) < 0.05f);

    rig.on (60);
    rig.play (0.3);
    CHECK (std::fabs (rig.out (outEnv) - 8.0f) < 0.1f);
    rig.off (60);
    rig.play (0.5);
    CHECK (rig.out (outEnv) < 0.05f);

    rig.outside (inEnvGate, 5.0f); // the envelope by itself
    rig.play (0.3);
    CHECK (rig.out (outEnv) > 7.5f && rig.out (outGate) < 1.0f);

    // The model socket moves within the bank, and with a trigger only then.
    Rig models;
    models.outside (inModel, 5.0f);
    models.play (0.05);
    CHECK (models.engine.modelPlaying() == wavetable);
    models.set (Choice::model, bassDrum);
    models.engine.patchBay().writeExternal (inModel, 0.0f);
    models.play (0.05);
    CHECK (models.engine.modelPlaying() == bassDrum);
    models.outside (inTrig, 0.0f);
    models.engine.patchBay().writeExternal (inModel, 5.0f);
    models.play (0.05);
    CHECK (models.engine.modelPlaying() == bassDrum);
    models.engine.patchBay().writeExternal (inTrig, 5.0f);
    models.play (0.05);
    CHECK (models.engine.modelPlaying() == toms);

    // LEVEL opens the oscillator's own low-pass gate: silent at 0 V.
    Rig level;
    level.outside (inLevel, 0.0f);
    level.on (60);
    level.play (0.8);
    CHECK (rms (level.play (0.1, outOsc1)) < 0.05);
    level.engine.patchBay().writeExternal (inLevel, 5.0f);
    level.play (0.1);
    CHECK (rms (level.play (0.1, outOsc1)) > 0.8);

    // RUN and RESET by socket.
    Rig run;
    run.outside (inPlay, 0.0f);
    run.engine.patchBay().writeExternal (inPlay, 5.0f);
    run.play (0.01);
    CHECK (run.engine.isRunning());

    // Noise into the filter instead of the oscillator.
    Rig noisy;
    noisy.cable (inFilter, outNoise);
    noisy.set (vcaMode, vcaOn);
    noisy.play (0.1);
    CHECK (rms (noisy.play (0.3)) > 0.05);
}

void innerEnvelopeMovesTheKnobs()
{
    // With no cable, the amounts let the oscillator's own envelope in: the start differs from the end.
    Rig rig;
    rig.set (Choice::model, twoOperatorFm);
    rig.s.knobs[timbre] = 0.0f;
    rig.s.knobs[timbreAmount] = 1.0f;
    rig.s.knobs[gateDecay] = 0.3f;
    rig.apply();
    const auto roughness = [] (const std::vector<float>& s)
    {
        double sum = 0.0;
        for (size_t i = 1; i < s.size(); ++i)
            sum += std::fabs (s[i] - s[i - 1]);
        return sum / (double) s.size() / (rms (s) + 1.0e-9);
    };
    rig.on (60);
    rig.play (0.01);
    const double early = roughness (rig.play (0.03, outOsc1));
    rig.play (2.0);
    CHECK (early > 1.5 * roughness (rig.play (0.03, outOsc1)));
}

void newNotesDoNotClick()
{
    // The loudest click allowed over each sound, dark and low; a struck one has a stroke of its own, so those are left out.
    for (const int mode : { (int) vcaEnvelope, (int) vcaGate })
    {
        Settings s = plain();
        s.choices[Choice::model] = waveshaping;
        s.choices[vcaMode] = mode;
        s.knobs[timbre] = 0.0f;
        s.knobs[harmonics] = 0.0f;
        s.knobs[morph] = 0.5f;
        s.knobs[cutoff] = 300.0f;
        s.knobs[sustain] = 0.0f;
        s.knobs[decay] = 0.3f;
        Rig rig (s);
        const double db = omega::tests::retriggerClickDb (rate, [&] { return (double) rig.engine.tick(); }, [&] { rig.off (33); rig.engine.tick(); rig.on (33); });
        CHECK (db < -50.0);
        std::printf ("  a new note over one still sounding, amplifier mode %d: %.1f dB\n", mode, db);
    }
}

void switchesDoNotClick()
{
    for (const auto c : { Choice::model, filterMode, filterSource, filterPolarity, vcaMode, lfoShape })
    {
        Settings s = plain();
        s.choices[Choice::model] = c == filterMode ? twoOperatorFm : waveshaping; // dark and low; a sine where a high-pass would leave only what is sharp
        s.choices[lfoShape] = 1;
        s.knobs[timbre] = 0.0f;
        s.knobs[morph] = 0.5f;
        s.knobs[harmonics] = 0.0f;
        s.knobs[filterMod] = 0.05f;
        s.knobs[cutoff] = 300.0f;
        s.knobs[lfoRate] = 0.5f;
        s.choices[vcaMode] = c == vcaMode ? vcaOn : vcaEnvelope;
        Rig rig (s);
        rig.on (33);
        rig.play (0.5);
        omega::tests::ClickFilter filter (rate);
        double click = 0.0;
        float highest = 0.0f;
        for (int turn = 0; turn < 16; ++turn)
        {
            const int count = c == Choice::model ? 2 : choiceSpecs[c].count;
            rig.set (c, c == Choice::model ? (turn % 2 == 0 ? (int) twoOperatorFm : (int) waveshaping) : turn % count);
            for (const float x : rig.play (0.05 + 0.003 * turn))
            {
                highest = std::max (highest, std::fabs (x));
                const double sharp = std::fabs (filter.process (x));
                click = std::max (click, turn == 0 ? 0.0 : sharp);
            }
        }
        const double db = 20.0 * std::log10 (click / highest + 1.0e-9);
        CHECK (db < (c == filterMode ? -28.0 : -34.0));
        std::printf ("  switch %s: %.1f dB\n", choiceSpecs[c].id, db);
    }
}

void safeAtEverySetting()
{
    std::uint32_t seed = 11;
    const auto unit = [&seed] { seed = seed * 1664525u + 1013904223u; return (float) (seed >> 8) / 16777216.0f; };
    for (const double r : { 88200.0, 192000.0 })
    {
        Rig rig (plain(), r);
        rig.engine.setRunning (true, true);
        for (int turn = 0; turn < 500; ++turn)
        {
            for (size_t i = 0; i < rig.s.knobs.size(); ++i)
                rig.s.knobs[i] = unit() < 0.2f ? (unit() < 0.5f ? knobSpecs[i].min : knobSpecs[i].max) : knobSpecs[i].min + unit() * (knobSpecs[i].max - knobSpecs[i].min);
            for (size_t i = 0; i < rig.s.choices.size(); ++i)
                rig.s.choices[i] = std::min (choiceSpecs[i].count - 1, (int) (unit() * (float) choiceSpecs[i].count));
            rig.s.pattern = (int) (unit() * 63.9f);
            rig.s.shift = unit() < 0.3f;
            rig.s.keys = (std::uint32_t) (unit() * 8191.0f);
            rig.apply();
            rig.engine.press ((PanelButton) (int) (unit() * (float) (int) PanelButton::numButtons));
            for (int c = 0; c < 2; ++c)
                rig.cable ((int) (unit() * (float) numInputs), (int) (unit() * (float) (numOutputs + 1)) - 1);
            unit() < 0.5f ? rig.on ((int) (unit() * 127.0f), 100) : rig.off ((int) (unit() * 127.0f));
            const auto made = rig.play (0.02);
            const bool fine = std::all_of (made.begin(), made.end(), [] (float x) { return std::isfinite (x) && std::fabs (x) <= 1.6f; });
            CHECK (fine);
            const auto& p = rig.engine.memory().pattern();
            CHECK (p.length >= 1 && p.length <= 32);
            if (! fine)
                return;
        }
        rig.s = plain(); // and it plays on when all that is over
        for (int i = 0; i < rig.engine.patchBay().numLeads(); ++i)
            rig.engine.patchBay().setCable (i, 0);
        rig.engine.patchBay().resolveIfChanged();
        rig.apply();
        rig.engine.allNotesOff();
        rig.engine.setRunning (false, true);
        if (rig.engine.panel().recording)
            rig.engine.press (PanelButton::record);
        rig.on (60);
        rig.play (0.5);
        CHECK (rms (rig.play (0.2)) > 0.03);
    }
}

void everyKnobIsHeard()
{
    const auto sound = [] (int knobToMove, bool high)
    {
        Settings s = plain();
        s.choices[Choice::model] = waveshaping;
        s.choices[vcaMode] = vcaEnvelope;
        s.knobs[cutoff] = 2000.0f;
        s.knobs[sustain] = 0.4f;
        s.knobs[filterMod] = 0.3f;
        s.knobs[fmAmount] = s.knobs[timbreAmount] = s.knobs[morphAmount] = 0.4f;
        if (knobToMove >= 0)
            s.knobs[(size_t) knobToMove] = high ? knobSpecs[knobToMove].max : knobSpecs[knobToMove].min;
        Rig rig (s);
        rig.outside (inTrig, 0.0f); // so that the oscillator's low-pass gate is heard
        rig.on (48);
        rig.play (0.01);
        rig.engine.patchBay().writeExternal (inTrig, 5.0f);
        auto made = rig.play (0.25);
        rig.on (55); // for the glide
        const auto more = rig.play (0.1);
        made.insert (made.end(), more.begin(), more.end());
        return made;
    };
    for (int k = 0; k < numKnobs; ++k)
    {
        if (k == vcMix || k == tempo || k == swing || k == lfoRate)
            continue; // tested by themselves
        const auto a = sound (k, false), b = sound (k, true);
        double apart = 0.0;
        for (size_t i = 0; i < a.size(); ++i)
            apart += std::fabs (a[i] - b[i]);
        CHECK (apart / (double) a.size() > 0.002);
        if (apart / (double) a.size() <= 0.002)
            std::printf ("  not heard: %s\n", knobSpecs[k].id);
    }
}

void sameEveryTime()
{
    const auto sound = [] (int m)
    {
        Rig rig;
        rig.set (Choice::model, m);
        rig.engine.setRunning (true, true);
        return rig.play (0.4);
    };
    for (const int m : { (int) noiseFilter, (int) dust, (int) rain, (int) snareDrum, (int) twoOperatorFm, (int) chiptune })
        CHECK (sound (m) == sound (m));
}

// The sounds share their working memory: what the one before left there must not be heard in the next.
void modelsLeaveNothingBehind()
{
    const auto after = [] (int before, int m)
    {
        MacroOscillator oscillator;
        oscillator.prepare (rate);
        MacroOscillator::Controls c;
        std::vector<float> out;
        for (const int now : { before, (int) virtualAnalog, m }) // the oscillator takes turns with two, so the third plays where the first did
        {
            c.model = now;
            for (int i = 0; i < 9600; ++i)
            {
                c.gate = i < 4800;
                const auto pair = oscillator.next (c);
                if (now == m)
                    out.push_back (pair.one);
            }
        }
        return out;
    };
    for (const int m : { (int) sixOperatorsOne, (int) sixOperatorsThree, (int) modalStrings, (int) wavetable, (int) waveTerrain })
        for (const int before : { (int) additive, (int) speech, (int) stringMachine, (int) chords })
            CHECK (after (before, m) == after (superSaw, m));
}
} // namespace

int main()
{
    const std::pair<const char*, std::function<void()>> tests[] {
        { "every model is heard", everyModelIsHeard }, { "plays in tune", playsInTune }, { "as loud at every rate", loudAlikeAtEveryRate },
        { "the sequencer", sequencerPlays }, { "after a long stop", stoppedForLongItStartsClean }, { "swing", swings }, { "with the song", followsTheSong },
        { "the TEMPO socket", tempoSocketTakesPulses }, { "the arpeggiator", arpeggiates }, { "editing", panelEditsThePattern }, { "recording", records }, { "the low-pass gate's knobs", gateHasItsColourAndDecay },
        { "the keyboard", keyboardPlays }, { "struck sounds", struckSoundsTakeEveryKey }, { "sockets", socketsWork }, { "the inner envelope", innerEnvelopeMovesTheKnobs },
        { "new notes", newNotesDoNotClick }, { "switches", switchesDoNotClick }, { "any setting", safeAtEverySetting }, { "every knob", everyKnobIsHeard }, { "the same every time", sameEveryTime },
        { "nothing left behind", modelsLeaveNothingBehind } };
    for (const auto& [name, test] : tests)
    {
        const int before = failures;
        test();
        std::printf ("%s %s\n", failures == before ? "ok  " : "FAIL", name);
    }
    std::printf (failures == 0 ? "all passed\n" : "%d checks failed\n", failures);
    return failures == 0 ? 0 : 1;
}
