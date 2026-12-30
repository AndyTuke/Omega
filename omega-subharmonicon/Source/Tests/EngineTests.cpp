// Unit tests for the Subharmonicon engine: JUCE-free, so a plain executable run by CTest.

#include "Audio/SubharmoniconEngine.h"

#include <Tests/NoDialogs.h>
#include <Tests/RetriggerClick.h>
#include <algorithm>
#include <cmath>
#include <cstdio>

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
using namespace omega::subharmonicon;
int failures = 0;
constexpr double sr = 96000.0;

Settings baseSettings()
{
    Settings s;
    for (size_t i = 0; i < s.knobs.size(); ++i)
        s.knobs[i] = knobSpecs[i].defaultValue;
    s.hostSync = false;
    s.drift = false;
    return s;
}

struct Rig
{
    SubharmoniconEngine engine;
    Settings settings = baseSettings();
    Rig() { engine.prepare (sr); apply(); }
    void apply() { engine.setSettings (settings); }
    void knob (int k, float v) { settings.knobs[(size_t) k] = v; }
    void cable (int input, int source) { engine.patchBay().setCable (input, source + 1); engine.patchBay().resolveIfChanged(); }
    double peak (double seconds)
    {
        double p = 0.0;
        for (int i = 0; i < (int) (seconds * sr); ++i)
            p = std::max (p, (double) std::fabs (engine.tick()));
        return p;
    }
    void run (double seconds) { for (int i = 0; i < (int) (seconds * sr); ++i) engine.tick(); }
};

int risingZeroCrossings (Rig& rig, int output, double seconds)
{
    int crossings = 0;
    float previous = 0.0f;
    for (int i = 0; i < (int) (seconds * sr); ++i)
    {
        rig.engine.tick();
        const float v = rig.engine.patchBay().readOutput (output);
        if (previous < 0.0f && v >= 0.0f)
            ++crossings;
        previous = v;
    }
    return crossings;
}

// How many times a sequencer moved to a new step (or the same one: count clock pulses instead).
int sequencerPulses (Rig& rig, int clockOutput, double seconds)
{
    int pulses = 0;
    bool wasHigh = false;
    for (int i = 0; i < (int) (seconds * sr); ++i)
    {
        rig.engine.tick();
        const bool high = rig.engine.patchBay().readOutput (clockOutput) > 2.5f;
        pulses += (high && ! wasHigh) ? 1 : 0;
        wasHigh = high;
    }
    return pulses;
}

void subOscillatorsAreExactUndertones()
{
    Rig a, b, m;
    m.knob (vco1Freq, 440.0f);
    m.settings.assign[0][0] = false;
    m.apply();
    m.run (0.05);
    const int main = risingZeroCrossings (m, outVco1, 1.0);
    for (auto* r : { &a, &b })
    {
        r->knob (vco1Freq, 440.0f);
        r->knob (vco1Sub1, 2.0f);
        r->knob (vco1Sub2, 5.0f);
        r->settings.assign[0][0] = false;
        r->apply();
        r->run (0.05);
    }
    const int sub1 = risingZeroCrossings (a, outVco1Sub1, 1.0);
    const int sub2 = risingZeroCrossings (b, outVco1Sub2, 1.0);
    CHECK (std::abs (main - 440) <= 2);
    CHECK (std::abs (sub1 - 220) <= 2);
    CHECK (std::abs (sub2 - 88) <= 2);
}

void sequencerPitchFollowsTheQuantizeSetting()
{
    Rig rig;
    rig.knob (seq1Step2, 0.1f);          // 0.1 of +/-2 octaves = 0.2 V: not on a semitone
    rig.apply();
    rig.engine.press (Button::next);
    rig.run (0.01);
    CHECK (rig.engine.currentStep (0) == 1);
    const float volts = rig.engine.sequencerVolts (0);
    CHECK (std::fabs (volts * 12.0f - std::round (volts * 12.0f)) < 1.0e-4f); // 12-ET: on a semitone

    rig.settings.tuning = omega::Tuning::off;
    rig.apply();
    rig.run (0.01);
    CHECK (std::fabs (rig.engine.sequencerVolts (0) - 0.2f) < 1.0e-4f);

    rig.settings.tuning = omega::Tuning::ji8;
    rig.apply();
    rig.run (0.01);
    const float ji = rig.engine.sequencerVolts (0);
    CHECK (std::fabs (ji - std::log2 (9.0f / 8.0f)) < 1.0e-4f || std::fabs (ji - std::log2 (5.0f / 4.0f)) < 1.0e-4f
           || std::fabs (ji) < 1.0e-4f); // a just-major note
}

void rhythmGeneratorDividesTheTempo()
{
    Rig rig;
    rig.knob (tempo, 8.0f);
    rig.knob (rhythm1, 17.0f - 4.0f); // divide by 4
    for (int n = 1; n < numRhythms; ++n)
        for (int s = 0; s < numSequencers; ++s)
            rig.settings.rhythmTo[n][s] = false;
    rig.settings.rhythmTo[0][0] = true;
    rig.settings.rhythmTo[0][1] = false;
    rig.apply();
    const int pulses = sequencerPulses (rig, outSeq1Clk, 2.0);
    CHECK (pulses >= 3 && pulses <= 5);   // 8 Hz / 4 = 2 per second
}

void twoRhythmsMakeAPolyrhythm()
{
    Rig rig;
    rig.knob (tempo, 8.0f);
    rig.knob (rhythm1, 17.0f - 3.0f);
    rig.knob (rhythm2, 17.0f - 4.0f);
    for (int n = 0; n < numRhythms; ++n)
        for (int s = 0; s < numSequencers; ++s)
            rig.settings.rhythmTo[n][s] = (n < 2 && s == 0);
    rig.apply();
    const int merged = sequencerPulses (rig, outSeq1Clk, 3.0);   // 24 base pulses: 8 + 6, minus coincidences
    CHECK (merged >= 11 && merged <= 15);

    Rig xorRig;
    xorRig.knob (tempo, 8.0f);
    xorRig.knob (rhythm1, 17.0f - 4.0f);
    xorRig.knob (rhythm2, 17.0f - 4.0f); // identical: they cancel exactly
    xorRig.settings.xorLogic = true;
    for (int n = 0; n < numRhythms; ++n)
        for (int s = 0; s < numSequencers; ++s)
            xorRig.settings.rhythmTo[n][s] = (n < 2 && s == 0);
    xorRig.apply();
    CHECK (sequencerPulses (xorRig, outSeq1Clk, 2.0) == 0);
}

void sequencersStepThroughFourAndWrap()
{
    Rig rig;
    rig.knob (tempo, 8.0f);
    rig.knob (rhythm1, 16.0f);
    rig.settings.rhythmTo[0][0] = true;
    rig.apply();
    int last = -1, changes = 0;
    bool wrapped = false;
    for (int i = 0; i < (int) (1.5 * sr); ++i)
    {
        rig.engine.tick();
        const int s = rig.engine.currentStep (0);
        if (s != last)
        {
            if (last == 3 && s == 0)
                wrapped = true;
            last = s;
            ++changes;
        }
    }
    CHECK (wrapped);
    CHECK (changes >= 5);
}

void resetReturnsToStepOne()
{
    Rig rig;
    rig.knob (tempo, 8.0f);
    rig.knob (rhythm1, 16.0f);
    rig.apply();
    rig.run (0.7);
    CHECK (rig.engine.currentStep (0) != 0);
    rig.settings.resetButton = true;
    rig.apply();
    rig.run (0.01);
    CHECK (rig.engine.currentStep (0) == 0);
    rig.run (0.5);                       // held: it stays on step 1
    CHECK (rig.engine.currentStep (0) == 0);
    rig.settings.resetButton = false;
    rig.apply();
    rig.run (0.8);                       // released: about six pulses, so it is part-way round
    CHECK (rig.engine.currentStep (0) != 0);
}

void egButtonControlsWhetherStepsMakeSound()
{
    Rig off, on;
    off.settings.egMode = 0;
    for (auto* r : { &off, &on })
    {
        r->knob (tempo, 8.0f);
        r->knob (vcaDecay, 0.3f);
        r->apply();
    }
    CHECK (off.peak (1.0) < 1.0e-4);
    CHECK (on.peak (1.0) > 0.05);

    // With the EG off, the TRIGGER button is a gate: it sounds, and holds the VCA open.
    off.settings.triggerButton = true;
    off.apply();
    CHECK (off.peak (0.5) > 0.05);
}

void heldEgDrones()
{
    Rig rig;
    rig.settings.egMode = 2;
    rig.knob (tempo, 0.4f);
    rig.apply();
    CHECK (rig.peak (1.0) > 0.05);
    CHECK (rig.engine.patchBay().readOutput (outVcaEg) > 7.5f);
}

void attackIsNotRestartedByANewTrigger()
{
    Rig rig;
    rig.settings.egMode = 0;
    rig.knob (vcaAttack, 1.0f);
    rig.knob (vcaDecay, 1.0f);
    rig.settings.triggerButton = true;
    rig.apply();
    rig.run (0.3);
    const float before = rig.engine.patchBay().readOutput (outVcaEg);
    rig.settings.triggerButton = false;
    rig.apply();
    rig.run (0.01);
    rig.settings.triggerButton = true;   // a second trigger in the middle of the attack
    rig.apply();
    rig.run (0.2);
    CHECK (rig.engine.patchBay().readOutput (outVcaEg) > before + 0.5f); // still climbing, not restarted
}

void patchCablesMoveThePitchOfAnotherOscillator()
{
    // VCO 2 follows VCO 1's pitch input until it has its own cable.
    Rig plain, shifted;
    for (auto* r : { &plain, &shifted })
    {
        r->knob (vco1Freq, 300.0f);
        r->knob (vco2Freq, 300.0f);
        r->settings.assign[0][0] = false;
        r->settings.assign[1][0] = false;
        r->apply();
    }
    shifted.cable (inVco1, 1);          // +5 V into VCO 1's input: 5 octaves up
    plain.run (0.02);
    shifted.run (0.02);
    const int base = risingZeroCrossings (plain, outVco2, 0.2);
    const int moved = risingZeroCrossings (shifted, outVco2, 0.2);
    CHECK (std::abs (base - 60) <= 2);
    CHECK (std::abs (moved - 1920) <= 40);
}

void playStopsTheClock()
{
    Rig rig;
    rig.knob (tempo, 8.0f);
    rig.apply();
    CHECK (sequencerPulses (rig, outClock, 1.0) >= 7);
    rig.engine.press (Button::play);
    CHECK (! rig.engine.isPlaying());
    rig.run (0.05);
    CHECK (sequencerPulses (rig, outClock, 1.0) == 0);
}

void mixerLevelsSetWhatIsHeard()
{
    Rig rig;
    for (int c = 0; c < 6; ++c)
        rig.knob (vco1Level + c, 0.0f);
    rig.settings.egMode = 2;
    rig.apply();
    rig.run (0.5); // the knobs glide down and the last of the sound dies away
    CHECK (rig.peak (0.5) < 1.0e-4);
    rig.knob (vco2Sub2Level, 1.0f);
    rig.apply();
    CHECK (rig.peak (0.5) > 0.05);
}

void midiNoteOffsetsTheOscillatorsFromMiddleC()
{
    Rig a, b;
    for (auto* r : { &a, &b })
    {
        r->knob (vco1Freq, 300.0f);
        r->settings.assign[0][0] = false;
        r->apply();
    }
    b.engine.noteOn (72);       // an octave above C4
    a.run (0.02);
    b.run (0.02);
    const int low = risingZeroCrossings (a, outVco1, 0.2);
    const int high = risingZeroCrossings (b, outVco1, 0.2);
    CHECK (std::abs (high - 2 * low) <= 3);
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

// Starting the host mid-song lands both sequencers where they would be had they played from bar 1:
// the rhythm generators' combined steps are counted exactly, with OR and with XOR.
void sequencersLockToTheHostTimeline()
{
    for (bool xorLogic : { false, true })
        for (int pulses : { 7, 23, 61 })
        {
            Rig fromStart, midSong;
            for (Rig* rig : { &fromStart, &midSong })
            {
                rig->settings.hostSync = true;
                rig->settings.hostPulsesPerQuarter = 4;
                rig->settings.xorLogic = xorLogic;
                // Divisions 2, 3, 4 and 5; SEQ 1 follows rhythms 1 to 3, SEQ 2 rhythms 3 and 4.
                for (int n = 0; n < 4; ++n)
                    rig->knob (rhythm1 + n, (float) (17 - (2 + n)));
                const bool to[4][2] = { { true, false }, { true, false }, { true, true }, { false, true } };
                for (int n = 0; n < 4; ++n)
                    for (int s = 0; s < 2; ++s)
                        rig->settings.rhythmTo[n][s] = to[n][s];
                rig->apply();
            }
            hostPlay (fromStart.engine, 0.0, pulses * samplesPerPulse (sr) + 200);
            hostPlay (midSong.engine, pulses * 0.25, 200);
            CHECK (midSong.engine.currentStep (0) == fromStart.engine.currentStep (0));
            CHECK (midSong.engine.currentStep (1) == fromStart.engine.currentStep (1));
        }
}

// A pre-roll: the host starts before bar 1. Bar 1 still plays step 1 on the beat, as if started there.
void aPreRollStillLandsOnBarOne()
{
    for (bool xorLogic : { false, true })
        for (int preRoll : { 1, 5, 16, 33 }) // pulses before position 0
        {
            Rig fromBarOne, early;
            for (Rig* rig : { &fromBarOne, &early })
            {
                rig->settings.hostSync = true;
                rig->settings.hostPulsesPerQuarter = 4;
                rig->settings.xorLogic = xorLogic;
                for (int n = 0; n < 4; ++n)
                    rig->knob (rhythm1 + n, (float) (17 - (2 + n)));
                const bool to[4][2] = { { true, false }, { true, false }, { true, true }, { false, true } };
                for (int n = 0; n < 4; ++n)
                    for (int s = 0; s < 2; ++s)
                        rig->settings.rhythmTo[n][s] = to[n][s];
                rig->apply();
            }
            for (int pulses : { 0, 9 })
            {
                Rig a = fromBarOne, b = early;
                hostPlay (a.engine, 0.0, pulses * samplesPerPulse (sr) + 200);
                hostPlay (b.engine, -preRoll * 0.25, (preRoll + pulses) * samplesPerPulse (sr) + 200);
                CHECK (b.engine.currentStep (0) == a.engine.currentStep (0));
                // On pulse 0 SEQ 2's two rhythms cancel under XOR, so it takes no step there: one is still waiting for
                // step 1, the other holds the pre-roll's last step.
                if (! xorLogic || pulses > 0)
                    CHECK (b.engine.currentStep (1) == a.engine.currentStep (1));
            }
        }
}

// A moving knob arrives as one jump per block; the output must glide, not step.
void volumeAutomationDoesNotStep()
{
    Rig rig;
    rig.settings.egMode = 2; // held open
    rig.knob (cutoff, 200.0f);
    rig.knob (vcfEgAmt, 0.0f);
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

void lostNoteOffsAreReleased()
{
    Rig rig;
    rig.settings.egMode = 0; // only the key opens the gate
    rig.apply();
    const auto gate = [&rig] { rig.run (0.01); return rig.engine.patchBay().readOutput (outTrigger) > 2.5f; };
    rig.engine.noteOn (60);
    CHECK (gate());
    rig.engine.allNotesOff();
    CHECK (! gate());
    rig.engine.noteOn (60);
    CHECK (gate());
    rig.engine.prepare (sr); // the host stops and restarts audio
    CHECK (! gate());
}

// The family's retrigger check (RetriggerClick.h), with SMOOTH off as the proof that it can hear a click.
void retriggeringASoundingNoteDoesNotClick()
{
    double click[2] = {};
    for (const bool smooth : { false, true })
    {
        Rig rig;
        rig.knob (vco1Freq, 60.0f);
        rig.knob (cutoff, 100.0f);
        for (const int off : { vco2Level, vco1Sub1Level, vco1Sub2Level, vco2Sub1Level, vco2Sub2Level, vcfEgAmt, resonance })
            rig.knob (off, 0.0f);
        rig.knob (vcaAttack, 0.001f);
        rig.knob (vcaDecay, 0.3f);
        rig.settings.smooth = smooth;
        rig.apply();
        if (rig.engine.isPlaying())
            rig.engine.press (Button::play);
        rig.run (0.05);
        int pressed = 0; // samples until the button is let go
        click[smooth] = omega::tests::retriggerClickDb (
            sr,
            [&]
            {
                if (pressed > 0 && --pressed == 0)
                {
                    rig.settings.triggerButton = false;
                    rig.apply();
                }
                return rig.engine.tick();
            },
            [&]
            {
                pressed = 300;
                rig.settings.triggerButton = true;
                rig.apply();
            });
    }
    std::printf ("retrigger click: SMOOTH off %.1f dB, on %.1f dB\n", click[0], click[1]);
    CHECK (click[1] < -45.0);
    CHECK (click[1] < click[0] - 10.0);
}

int main()
{
    retriggeringASoundingNoteDoesNotClick();
    lostNoteOffsAreReleased();
    volumeAutomationDoesNotStep();
    sequencersLockToTheHostTimeline();
    aPreRollStillLandsOnBarOne();
    subOscillatorsAreExactUndertones();
    sequencerPitchFollowsTheQuantizeSetting();
    rhythmGeneratorDividesTheTempo();
    twoRhythmsMakeAPolyrhythm();
    sequencersStepThroughFourAndWrap();
    resetReturnsToStepOne();
    egButtonControlsWhetherStepsMakeSound();
    heldEgDrones();
    attackIsNotRestartedByANewTrigger();
    patchCablesMoveThePitchOfAnotherOscillator();
    playStopsTheClock();
    mixerLevelsSetWhatIsHeard();
    midiNoteOffsetsTheOscillatorsFromMiddleC();

    std::printf (failures == 0 ? "All Subharmonicon engine tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
