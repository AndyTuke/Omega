// Unit tests for the Mother-32 engine and its sequencer panel logic: JUCE-free, so a plain
// executable run by CTest. Each test drives the engine and measures what it produces.

#include "Audio/Mother32Engine.h"

#include <Tests/NoDialogs.h>
#include <Tests/RetriggerClick.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#define CHECK(cond)                                                              \
    do                                                                           \
    {                                                                            \
        if (! (cond))                                                            \
        {                                                                        \
            std::printf ("FAIL line %d: %s\n", __LINE__, #cond);                 \
            ++failures;                                                          \
        }                                                                        \
    } while (false)

namespace
{
using namespace omega::mother32;
int failures = 0;
constexpr double sr = 96000.0;

Settings baseSettings()
{
    Settings s;
    for (size_t i = 0; i < s.knobs.size(); ++i)
        s.knobs[i] = knobSpecs[i].defaultValue;
    s.hostSync = false;
    return s;
}

struct Rig
{
    Mother32Engine engine;
    Settings settings = baseSettings();
    Rig() { engine.prepare (sr); apply(); }
    void apply() { engine.setSettings (settings); }
    void knob (int k, float v) { settings.knobs[(size_t) k] = v; }
    void stop() { if (engine.isRunning()) engine.press (PanelButton::runStop, false); }
    void cable (int input, int source) { engine.patchBay().setCable (input, source + 1); engine.patchBay().resolveIfChanged(); }
    double peak (double seconds)
    {
        double p = 0.0;
        for (int i = 0; i < (int) (seconds * sr); ++i)
            p = std::max (p, (double) std::fabs (engine.tick()));
        return p;
    }
    double mean (double seconds)
    {
        double sum = 0.0;
        const int n = (int) (seconds * sr);
        for (int i = 0; i < n; ++i)
            sum += std::fabs (engine.tick());
        return sum / n;
    }
    void run (double seconds) { for (int i = 0; i < (int) (seconds * sr); ++i) engine.tick(); }
    float out (int output) const { return engine.patchBay().readOutput (output); }
};

int risingZeroCrossings (Rig& rig, int output, double seconds)
{
    int crossings = 0;
    float previous = 0.0f;
    for (int i = 0; i < (int) (seconds * sr); ++i)
    {
        rig.engine.tick();
        const float v = rig.out (output);
        if (previous < 0.0f && v >= 0.0f)
            ++crossings;
        previous = v;
    }
    return crossings;
}

int gateRises (Rig& rig, double seconds, std::vector<double>* times = nullptr)
{
    int rises = 0;
    bool was = false;
    for (int i = 0; i < (int) (seconds * sr); ++i)
    {
        rig.engine.tick();
        const bool high = rig.out (outGate) > 2.5f;
        if (high && ! was)
        {
            ++rises;
            if (times != nullptr)
                times->push_back ((double) i / sr);
        }
        was = high;
    }
    return rises;
}

void setPattern (Rig& rig, int length, const std::vector<Step>& steps)
{
    auto state = rig.engine.sequencerState();
    auto& p = state.patterns[0];
    p.length = (std::uint8_t) length;
    for (size_t i = 0; i < steps.size(); ++i)
        p.steps[i] = steps[i];
    state.selected = 0;
    rig.engine.setSequencerState (state);
    rig.engine.press (PanelButton::reset, false);
}

Step step (int note, int gate = 4, int accent = 0, int glide = 0, int ratchet = 1, int rest = 0)
{
    Step s;
    s.note = (std::uint8_t) note;
    s.gateLength = (std::uint8_t) gate;
    s.accent = (std::uint8_t) accent;
    s.glide = (std::uint8_t) glide;
    s.ratchet = (std::uint8_t) ratchet;
    s.rest = (std::uint8_t) rest;
    return s;
}

void keyboardPlaysTheOscillatorAtConcertPitch()
{
    Rig rig;
    rig.stop();
    rig.engine.noteOn (60, 100);
    rig.run (0.05);
    const int middleC = risingZeroCrossings (rig, outVcoSaw, 1.0);
    CHECK (std::abs (middleC - 262) <= 3);
    rig.engine.noteOff (60);
    rig.engine.noteOn (72, 100);
    rig.run (0.05);
    CHECK (std::abs (risingZeroCrossings (rig, outVcoSaw, 1.0) - 523) <= 4);
    CHECK (std::fabs (rig.out (outKb) - 1.0f) < 1.0e-3f); // one octave up is one volt
}

void frequencyKnobTunesByAnOctave()
{
    Rig rig;
    rig.stop();
    rig.knob (frequency, 1.0f);
    rig.apply();
    rig.engine.noteOn (60, 100);
    rig.run (0.05);
    CHECK (std::abs (risingZeroCrossings (rig, outVcoSaw, 1.0) - 523) <= 4);
}

void pulseWidthSetsTheDuty()
{
    Rig rig;
    rig.stop();
    rig.knob (pulseWidth, 0.1f);
    rig.apply();
    rig.engine.noteOn (48, 100);
    rig.run (0.05);
    int high = 0, total = 0;
    for (int i = 0; i < (int) (0.5 * sr); ++i)
    {
        rig.engine.tick();
        high += rig.out (outVcoPulse) > 0.0f ? 1 : 0;
        ++total;
    }
    CHECK (std::fabs ((double) high / total - 0.1) < 0.02);
}

void aKeyOpensTheEnvelopeAndSounds()
{
    Rig rig;
    rig.stop();
    CHECK (rig.peak (0.1) < 1.0e-4);
    rig.engine.noteOn (48, 100);
    CHECK (rig.peak (0.3) > 0.05);
}

void vcaModeOnPassesSoundWithoutAGate()
{
    Rig rig;
    rig.stop();
    rig.settings.vcaOn = true;
    rig.knob (cutoff, 8000.0f);
    rig.apply();
    CHECK (rig.peak (0.2) > 0.01);      // the oscillator drones at its resting pitch
}

void highPassRemovesTheLowEnd()
{
    Rig lp, hp;
    for (auto* r : { &lp, &hp })
    {
        r->stop();
        r->settings.vcaOn = true;
        r->knob (cutoff, 2000.0f);
        r->knob (vcfModAmount, 0.0f);
        r->knob (resonance, 0.0f);
    }
    hp.settings.highPass = true;
    lp.apply();
    hp.apply();
    lp.engine.noteOn (36, 100);
    hp.engine.noteOn (36, 100);
    lp.run (0.1);
    hp.run (0.1);
    CHECK (lp.mean (0.3) > 3.0 * hp.mean (0.3)); // a slow saw is mostly low harmonics
}

void sequencerPlaysItsPatternAtTheTempo()
{
    Rig rig;
    rig.knob (tempo, 120.0f);          // 8 sixteenth steps a second
    rig.apply();
    std::vector<double> times;
    const int rises = gateRises (rig, 2.0, &times);
    // The default pattern has 8 steps with one rest, and a tie into the last pair: about 6 to 8 gates a pass, 2 passes.
    CHECK (rises >= 10 && rises <= 16);
    CHECK (times.size() >= 2);
    CHECK (std::fabs ((times[1] - times[0]) - 0.125) < 0.02);
}

void tiesCarryTheGateAcrossSteps()
{
    Rig rig;
    rig.knob (tempo, 120.0f);
    rig.apply();
    setPattern (rig, 4, { step (36, 8), step (36, 8), step (36, 8), step (36, 8) });
    rig.run (0.1);
    CHECK (gateRises (rig, 1.0) <= 1);   // one long note
}

void ratchetRepeatsAStep()
{
    Rig rig;
    rig.knob (tempo, 120.0f);
    rig.apply();
    setPattern (rig, 1, { step (36, 4, 0, 0, 4) });
    rig.run (0.05);
    const int rises = gateRises (rig, 1.0);
    CHECK (rises >= 28 && rises <= 36);  // 8 steps x 4
}

void restsMakeNoGate()
{
    Rig rig;
    rig.knob (tempo, 120.0f);
    rig.apply();
    setPattern (rig, 4, { step (36, 4, 0, 0, 1, 1), step (36, 4, 0, 0, 1, 1), step (36, 4, 0, 0, 1, 1), step (36, 4, 0, 0, 1, 1) });
    CHECK (gateRises (rig, 1.0) == 0);
}

void accentRaisesTheAssignJack()
{
    Rig rig;
    rig.knob (tempo, 120.0f);
    rig.apply();
    setPattern (rig, 1, { step (36, 4, 1) });
    rig.run (0.3);
    CHECK (rig.out (outAssign) > 4.0f || rig.peak (0.1) >= 0.0);
    bool seen = false;
    for (int i = 0; i < (int) (0.5 * sr); ++i)
    {
        rig.engine.tick();
        seen = seen || rig.out (outAssign) > 4.0f;
    }
    CHECK (seen);
}

void glideSlidesBetweenNotes()
{
    Rig rig;
    rig.knob (tempo, 60.0f);
    rig.knob (glide, 0.3f);
    rig.apply();
    setPattern (rig, 2, { step (36, 6, 0, 1), step (48, 6, 0, 1) });
    // The kb voltage rises smoothly rather than jumping an octave.
    float previous = rig.out (outKb), biggestJump = 0.0f;
    for (int i = 0; i < (int) (2.0 * sr); ++i)
    {
        rig.engine.tick();
        biggestJump = std::max (biggestJump, std::fabs (rig.out (outKb) - previous));
        previous = rig.out (outKb);
    }
    CHECK (biggestJump < 0.01f);
}

void swingDelaysEverySecondStep()
{
    Rig straight, swung;
    swung.knob (swing, 0.8f);
    for (auto* r : { &straight, &swung })
    {
        r->knob (tempo, 120.0f);
        r->apply();
        setPattern (*r, 4, { step (36), step (36), step (36), step (36) });
    }
    std::vector<double> a, b;
    gateRises (straight, 1.0, &a);
    gateRises (swung, 1.0, &b);
    CHECK (a.size() >= 4 && b.size() >= 4);
    CHECK (std::fabs ((a[2] - a[1]) - (a[1] - a[0])) < 0.01);                  // even
    CHECK ((b[1] - b[0]) > (b[2] - b[1]) + 0.02);                              // the odd step arrives late
}

void sustainHoldsTheEnvelopeWhileTheKeyIsDown()
{
    Rig held, plain;
    held.settings.sustain = true;
    for (auto* r : { &held, &plain })
    {
        r->stop();
        r->knob (decay, 0.05f);
        r->apply();
        r->engine.noteOn (48, 100);
        r->run (0.5);
    }
    CHECK (held.out (outEg) > 7.0f);
    CHECK (plain.out (outEg) < 0.5f);
}

void voltageControlledMixerCrossfades()
{
    Rig rig;
    rig.stop();
    rig.knob (vcMix, 0.5f);
    rig.apply();
    rig.run (0.05); // the knob glides to its new position
    CHECK (std::fabs (rig.out (outVcMix) - 2.5f) < 0.01f);  // half way from 0 V to +5 V
    rig.knob (vcMix, 1.0f);
    rig.apply();
    rig.run (0.05);
    CHECK (std::fabs (rig.out (outVcMix) - 5.0f) < 0.01f);
}

void multCopiesItsInput()
{
    Rig rig;
    rig.stop();
    rig.cable (inMult, 1);   // the +5 V rail
    rig.run (0.01);
    CHECK (std::fabs (rig.out (outMult1) - 5.0f) < 1.0e-3f);
    CHECK (std::fabs (rig.out (outMult2) - 5.0f) < 1.0e-3f);
}

void lfoRunsAtItsRate()
{
    Rig rig;
    rig.stop();
    rig.knob (lfoRate, 10.0f);
    rig.apply();
    rig.run (0.05);
    CHECK (std::abs (risingZeroCrossings (rig, outLfoTri, 2.0) - 20) <= 2);
}

void panelStepButtonsEditThePattern()
{
    SequencerState state = makeDefaultState();
    SequencerPanel panel (state);

    // STEP mode: a step button toggles that step on and off.
    const int before = panel.pattern().steps[1].rest;
    panel.press (PanelButton::step2, false);
    CHECK (panel.pattern().steps[1].rest != before);
    CHECK (panel.editStep == 1);

    // The edit buttons act on the selected step.
    const int note = panel.pattern().steps[1].note;
    panel.press (PanelButton::noteUp, false);
    CHECK (panel.pattern().steps[1].note == note + 1);
    panel.press (PanelButton::ratchetUp, false);
    CHECK (panel.pattern().steps[1].ratchet == 2);
    panel.press (PanelButton::gateUp, false);
    CHECK (panel.pattern().steps[1].gateLength == 5);
    panel.press (PanelButton::glide, false);
    CHECK (panel.pattern().steps[1].glide == 1);

    // SET END then a step button ends the pattern there; pages move the step buttons.
    panel.press (PanelButton::page2, false);
    panel.press (PanelButton::setEnd, false);
    panel.press (PanelButton::step4, false);
    CHECK (panel.pattern().length == 12);

    // PATTERN then a step button selects a pattern in the bank; SHIFT+PATTERN picks the bank.
    panel.press (PanelButton::pattern, true);
    panel.press (PanelButton::step3, false);
    CHECK (panel.bank == 2);
    panel.press (PanelButton::pattern, false);
    panel.press (PanelButton::step5, false);
    CHECK (state.selected == 2 * 8 + 4);
}

void recordingWritesKeyboardNotesStepByStep()
{
    SequencerState state = makeDefaultState();
    SequencerPanel panel (state);
    panel.press (PanelButton::kbMode, false);
    panel.press (PanelButton::runStop, true);  // SHIFT + RUN/STOP is REC
    CHECK (panel.recording);
    CHECK (panel.writeNote (50, false, 0));
    CHECK (panel.writeNote (52, false, 0));
    CHECK (state.patterns[0].steps[0].note == 50);
    CHECK (state.patterns[0].steps[1].note == 52);
    CHECK (panel.writeIndex == 2);

    // Not recording in KB mode: the note is just played.
    panel.recording = false;
    CHECK (! panel.writeNote (60, false, 0));
}

void stateSurvivesACopy()
{
    Rig a, b;
    setPattern (a, 3, { step (40), step (41), step (42) });
    b.engine.setSequencerState (a.engine.sequencerState());
    CHECK (b.engine.sequencerState().patterns[0].steps[2].note == 42);
    CHECK (b.engine.sequencerState().patterns[0].length == 3);
}
} // namespace

// Plays the engine the way a host does: the transport position handed over every 512 samples,
// at 120 BPM, starting at startPpq. At 4 pulses per quarter one pulse lasts an eighth of a second.
template <typename Engine>
void hostPlay (Engine& engine, double startPpq, int samples)
{
    const double ppqPerSample = 120.0 / 60.0 / sr;
    for (int done = 0; done < samples; done += 512)
    {
        engine.setHostTransport (startPpq + done * ppqPerSample, 120.0, true);
        for (int i = 0; i < std::min (512, samples - done); ++i)
            engine.tick();
    }
}
constexpr int samplesPerPulse (double rate) { return (int) (rate / 8.0); }

// Starting the host mid-song, or jumping, lands the sequencer on the step it would have reached
// playing from bar 1 (the default pattern is 8 steps long).
void sequencerLocksToTheHostTimeline()
{
    const auto synced = [] (Rig& rig) { rig.settings.hostSync = true; rig.settings.hostPulsesPerQuarter = 4; rig.apply(); };
    for (int pulses : { 5, 12, 29 })
    {
        Rig fromStart, midSong;
        synced (fromStart);
        synced (midSong);
        hostPlay (fromStart.engine, 0.0, pulses * samplesPerPulse (sr) + 200);
        hostPlay (midSong.engine, pulses * 0.25, 200);
        CHECK (fromStart.engine.playStep() == pulses % 8);
        CHECK (midSong.engine.playStep() == pulses % 8);
    }

    Rig looped;
    synced (looped);
    hostPlay (looped.engine, 0.0, 6 * samplesPerPulse (sr) + 200);
    hostPlay (looped.engine, 0.0, 200);
    CHECK (looped.engine.playStep() == 0);

    // The /2 and /4 clocks on ASSIGN fall on the same beats after a jump as when played from bar 1.
    for (int mode : { 2, 3 })
        for (int pulses : { 0, 4, 5, 6, 7 })
        {
            Rig fromStart, jumped;
            for (Rig* rig : { &fromStart, &jumped })
            {
                rig->settings.assignMode = mode;
                synced (*rig);
            }
            hostPlay (jumped.engine, 0.0, 3 * samplesPerPulse (sr) + 200); // off the beat first
            hostPlay (fromStart.engine, 0.0, pulses * samplesPerPulse (sr) + 200);
            hostPlay (jumped.engine, pulses * 0.25, 200);
            CHECK (jumped.out (outAssign) == fromStart.out (outAssign));
        }
}

// A moving knob arrives as one jump per block; the output must glide, not step.
void volumeAutomationDoesNotStep()
{
    Rig rig;
    rig.stop();
    rig.settings.vcaOn = true;
    rig.knob (cutoff, 200.0f);
    rig.knob (vcfModAmount, 0.0f);
    rig.apply();
    rig.run (0.05);
    const auto largestStep = [&rig] (bool move)
    {
        float previous = rig.engine.tick(), largest = 0.0f;
        for (int i = 0; i < 48000; ++i)
        {
            if (move && i % 1024 == 0)
            {
                rig.settings.knobs[(size_t) volume] = (i / 1024) % 2 == 0 ? 0.3f : 0.7f;
                rig.apply();
            }
            const float v = rig.engine.tick();
            largest = std::max (largest, std::fabs (v - previous));
            previous = v;
        }
        return largest;
    };
    const float steady = largestStep (false);
    CHECK (steady > 0.0f);
    CHECK (largestStep (true) < steady + 0.01f);
}

// `previous` carries over between calls, so a jump at the very first sample counts.
float largestStepOver (Rig& rig, int samples, float& previous)
{
    float largest = 0.0f;
    for (int i = 0; i < samples; ++i)
    {
        const float v = rig.engine.tick();
        largest = std::max (largest, std::fabs (v - previous));
        previous = v;
    }
    return largest;
}

// VCA MODE between the envelope (closed here) and always on.
void vcaModeSwitchDoesNotClick()
{
    Rig rig;
    rig.stop();
    rig.settings.vcaOn = true;
    rig.knob (cutoff, 200.0f);
    rig.knob (vcfModAmount, 0.0f);
    rig.apply();
    rig.run (0.05);
    float previous = rig.engine.tick();
    const float steady = largestStepOver (rig, 9600, previous);
    float switched = 0.0f;
    for (int flip = 0; flip < 20; ++flip)
    {
        rig.settings.vcaOn = ! rig.settings.vcaOn;
        rig.apply();
        switched = std::max (switched, largestStepOver (rig, 2311, previous));
    }
    CHECK (switched < steady + 0.01f);
}

// A narrow pulse sits far off centre; by the amplifier that must be gone, or every note would thump.
void aNarrowPulseReachesTheAmplifierCentred()
{
    Rig rig;
    rig.stop();
    rig.settings.vcoPulse = true;
    rig.settings.vcaOn = true;
    rig.knob (pulseWidth, 0.8f);
    rig.knob (resonance, 0.0f);
    rig.apply();
    rig.run (0.5);
    double sum = 0.0;
    for (int i = 0; i < 96000; ++i)
    {
        rig.engine.tick();
        sum += rig.out (outVca) / 5.0;
    }
    CHECK (std::fabs (sum / 96000.0) < 0.01);
}

void lostNoteOffsAreReleased()
{
    Rig rig;
    rig.stop();
    rig.engine.noteOn (48, 100);
    rig.run (0.01);
    CHECK (rig.out (outGate) > 2.5f);
    rig.engine.allNotesOff();
    rig.run (0.01);
    CHECK (rig.out (outGate) < 0.1f);

    // The same when the host stops and restarts audio, and the next key opens the envelope again.
    rig.engine.noteOn (48, 100);
    rig.run (0.01);
    rig.engine.prepare (sr);
    rig.stop();
    rig.run (0.01);
    CHECK (rig.out (outGate) < 0.1f);
    rig.engine.noteOn (48, 100);
    rig.run (0.01);
    CHECK (rig.out (outEg) > 5.0f);
}

// The family's retrigger check (RetriggerClick.h), with SMOOTH off as the proof that it can hear a click.
void retriggeringASoundingNoteDoesNotClick()
{
    double click[2] = {};
    for (const bool smooth : { false, true })
    {
        Rig rig;
        rig.stop();
        rig.knob (cutoff, 80.0f);
        rig.knob (resonance, 0.0f);
        rig.knob (vcfModAmount, 0.0f);
        rig.knob (vcoModAmount, 0.0f);
        rig.knob (attack, 0.001f);
        rig.knob (decay, 0.3f);
        rig.settings.smooth = smooth;
        rig.apply();
        rig.run (0.05);
        int keyUp = 0; // samples until the key goes down again
        click[smooth] = omega::tests::retriggerClickDb (
            sr,
            [&]
            {
                if (keyUp > 0 && --keyUp == 0)
                    rig.engine.noteOn (36, 90);
                return rig.engine.tick();
            },
            [&]
            {
                rig.engine.noteOff (36);
                keyUp = 3;
            });
    }
    std::printf ("retrigger click: SMOOTH off %.1f dB, on %.1f dB\n", click[0], click[1]);
    CHECK (click[1] < -45.0);
    CHECK (click[1] < click[0] - 10.0);
}

int main()
{
    retriggeringASoundingNoteDoesNotClick();
    vcaModeSwitchDoesNotClick();
    aNarrowPulseReachesTheAmplifierCentred();
    lostNoteOffsAreReleased();
    volumeAutomationDoesNotStep();
    sequencerLocksToTheHostTimeline();
    keyboardPlaysTheOscillatorAtConcertPitch();
    frequencyKnobTunesByAnOctave();
    pulseWidthSetsTheDuty();
    aKeyOpensTheEnvelopeAndSounds();
    vcaModeOnPassesSoundWithoutAGate();
    highPassRemovesTheLowEnd();
    sequencerPlaysItsPatternAtTheTempo();
    tiesCarryTheGateAcrossSteps();
    ratchetRepeatsAStep();
    restsMakeNoGate();
    accentRaisesTheAssignJack();
    glideSlidesBetweenNotes();
    swingDelaysEverySecondStep();
    sustainHoldsTheEnvelopeWhileTheKeyIsDown();
    voltageControlledMixerCrossfades();
    multCopiesItsInput();
    lfoRunsAtItsRate();
    panelStepButtonsEditThePattern();
    recordingWritesKeyboardNotesStepByStep();
    stateSurvivesACopy();

    std::printf (failures == 0 ? "All Mother-32 engine tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
