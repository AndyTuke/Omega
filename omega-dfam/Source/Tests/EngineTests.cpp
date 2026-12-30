// Unit tests for the DFAM engine: JUCE-free, so a plain executable run by CTest. Each test drives
// the engine and measures what it produces.

#include "Audio/DfamEngine.h"

#include <Tests/NoDialogs.h>
#include <Tests/RetriggerClick.h>
#include <Plugin/KnobSpec.h>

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
using namespace omega::dfam;
int failures = 0;
constexpr double sr = 96000.0;

Settings baseSettings()
{
    Settings s;
    for (size_t i = 0; i < s.knobs.size(); ++i)
        s.knobs[i] = knobSpecs[i].defaultValue;
    s.run = false;       // tests drive the triggers by hand
    s.hostSync = false;
    return s;
}

struct Rig
{
    DfamEngine engine;
    Settings settings = baseSettings();
    Rig() { engine.prepare (sr); apply(); }
    void apply() { engine.setSettings (settings); }
    void cable (int input, int source) { engine.patchBay().setCable (input, source + 1); engine.patchBay().resolveIfChanged(); }
    double peak (double seconds)
    {
        double p = 0.0;
        for (int i = 0; i < (int) (seconds * sr); ++i)
            p = std::max (p, (double) std::fabs (engine.tick()));
        return p;
    }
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

void silentUntilTriggeredThenDecays()
{
    Rig rig;
    CHECK (rig.peak (0.2) < 1.0e-4);
    rig.engine.press (Button::trigger);
    CHECK (rig.peak (0.15) > 0.05);
    CHECK (rig.peak (3.0) >= 0.0);  // let it die away
    CHECK (rig.peak (0.5) < 1.0e-3);
}

void defaultPatchIsAComfortableLevel()
{
    Rig rig;
    rig.engine.press (Button::trigger);
    const double p = rig.peak (0.3);
    std::printf ("default hit peak %.3f\n", p);
    CHECK (p > 0.15 && p < 1.0);
}

void lowestVelocityIsSilent()
{
    Rig rig;
    for (int i = 0; i < numSteps; ++i)
        rig.settings.knobs[(size_t) (velocity1 + i)] = 0.0f;
    rig.apply();
    rig.engine.press (Button::trigger);
    CHECK (rig.peak (0.5) < 1.0e-4);
}

void harderVelocityIsLouder()
{
    Rig soft, hard;
    for (int i = 0; i < numSteps; ++i)
    {
        soft.settings.knobs[(size_t) (velocity1 + i)] = 1.5f;
        hard.settings.knobs[(size_t) (velocity1 + i)] = 5.0f;
    }
    soft.apply();
    hard.apply();
    soft.engine.press (Button::trigger);
    hard.engine.press (Button::trigger);
    CHECK (hard.peak (0.3) > 1.5 * soft.peak (0.3));
}

void sequencerStepsOnItsClockAndWraps()
{
    Rig rig;
    rig.settings.run = true;
    rig.settings.knobs[tempo] = 8.0f;
    rig.apply();
    std::vector<int> seen;
    int last = -1;
    for (int i = 0; i < (int) (1.2 * sr); ++i)
    {
        rig.engine.tick();
        if (rig.engine.currentStep() != last)
        {
            last = rig.engine.currentStep();
            seen.push_back (last);
        }
    }
    CHECK (seen.size() >= 9);       // 8 steps a second
    CHECK (seen.front() == 0);      // starts on step 1
    CHECK (seen[7] == 7 && seen[8] == 0); // and wraps
}

void pitchKnobMovesTheOscillatorByOctaves()
{
    Rig a, b;
    a.settings.knobs[pitch1] = 0.0f;
    b.settings.knobs[pitch1] = 1.0f; // one volt, one octave
    for (auto* r : { &a, &b })
    {
        r->settings.knobs[vco1Freq] = 100.0f;
        r->apply();
        r->engine.press (Button::advance);
    }
    const int low = risingZeroCrossings (a, outVco1, 0.5);
    const int high = risingZeroCrossings (b, outVco1, 0.5);
    CHECK (std::abs (low - 50) <= 2);
    CHECK (std::abs (high - 100) <= 3);
}

void seqPitchModOffLeavesTheOscillatorAlone()
{
    Rig rig;
    rig.settings.knobs[pitch1] = 2.0f;
    rig.settings.knobs[vco1Freq] = 100.0f;
    rig.settings.seqPitchMod = SeqPitchMod::off;
    rig.apply();
    rig.engine.press (Button::advance);
    CHECK (std::abs (risingZeroCrossings (rig, outVco1, 0.5) - 50) <= 2);
}

void trianglesAndSquaresDiffer()
{
    Rig tri, sq;
    sq.settings.vco1Square = true;
    sq.apply();
    tri.engine.press (Button::trigger);
    sq.engine.press (Button::trigger);
    tri.peak (0.05);
    sq.peak (0.05);
    // A square sits at +/-5 V; a triangle's samples are spread through the range.
    float triMid = 0.0f, sqMid = 0.0f;
    for (int i = 0; i < 20000; ++i)
    {
        tri.engine.tick();
        sq.engine.tick();
        triMid += std::fabs (tri.engine.patchBay().readOutput (outVco1)) < 4.0f ? 1.0f : 0.0f;
        sqMid += std::fabs (sq.engine.patchBay().readOutput (outVco1)) < 4.0f ? 1.0f : 0.0f;
    }
    CHECK (triMid > 4.0f * sqMid + 100.0f);
}

void highPassRemovesTheLowEnd()
{
    Rig lp, hp;
    for (auto* r : { &lp, &hp })
    {
        r->settings.knobs[vco1Freq] = 55.0f;
        r->settings.knobs[vco2Level] = 0.0f;
        r->settings.knobs[cutoff] = 2000.0f;
        r->settings.knobs[vcfEgAmt] = 0.0f;
        r->settings.knobs[vcaDecay] = 2.0f;
    }
    hp.settings.highPass = true;
    lp.apply();
    hp.apply();
    lp.engine.press (Button::trigger);
    hp.engine.press (Button::trigger);
    const double lowPassPeak = lp.peak (0.3), highPassPeak = hp.peak (0.3);
    CHECK (lowPassPeak > 0.1);
    CHECK (highPassPeak < 0.3 * lowPassPeak);
}

void filterSelfOscillatesAtFullResonance()
{
    Rig rig;
    rig.settings.knobs[vco1Level] = 0.0f;
    rig.settings.knobs[vco2Level] = 0.0f;
    rig.settings.knobs[noiseLevel] = 0.0f;
    rig.settings.knobs[resonance] = 1.0f;
    rig.settings.knobs[cutoff] = 800.0f;
    rig.settings.knobs[vcfEgAmt] = 0.0f;
    rig.settings.knobs[vcaDecay] = 5.0f;
    rig.apply();
    rig.engine.press (Button::trigger);
    // Nothing is fed in, yet the VCA opens on a ringing filter: kick it with noise first.
    rig.settings.knobs[noiseLevel] = 1.0f;
    rig.apply();
    rig.peak (0.05);
    rig.settings.knobs[noiseLevel] = 0.0f;
    rig.apply();
    rig.peak (0.5);
    CHECK (rig.peak (0.3) > 0.02);
}

void cablesRoutePatchPoints()
{
    // The mixer's noise reaches the output only through the patch bay: unplugging the EXT AUDIO
    // normalling (patching 0 V into it) silences the noise channel.
    Rig noisy, muted;
    for (auto* r : { &noisy, &muted })
    {
        r->settings.knobs[vco1Level] = 0.0f;
        r->settings.knobs[vco2Level] = 0.0f;
        r->settings.knobs[noiseLevel] = 1.0f;
        r->settings.knobs[cutoff] = 12000.0f;
        r->apply();
    }
    muted.cable (inExtAudio, 0); // the 0 V rail
    noisy.peak (0.05); // the knobs glide to their new positions
    muted.peak (0.5);  // and what was sounding before the cable went in dies away
    noisy.engine.press (Button::trigger);
    muted.engine.press (Button::trigger);
    CHECK (noisy.peak (0.2) > 0.02);
    CHECK (muted.peak (0.2) < 1.0e-3);
}

void triggerOutputPulsesWhenTriggered()
{
    Rig rig;
    rig.engine.press (Button::trigger);
    int highSamples = 0;
    for (int i = 0; i < (int) (0.05 * sr); ++i)
    {
        rig.engine.tick();
        if (rig.engine.patchBay().readOutput (outTrigger) > 2.5f)
            ++highSamples;
    }
    CHECK (std::abs (highSamples - (int) (0.001 * sr)) <= 3); // about a millisecond
}

void advanceButtonStepsAndTriggersWhileStopped()
{
    Rig rig;
    rig.engine.press (Button::advance);
    const double p = rig.peak (0.2);
    CHECK (rig.engine.currentStep() == 0);
    CHECK (p > 0.02);
    rig.engine.press (Button::advance);
    rig.peak (0.01);
    CHECK (rig.engine.currentStep() == 1);
}

void runStopJackOverridesTheButton()
{
    Rig rig;
    rig.settings.run = false;
    rig.settings.knobs[tempo] = 8.0f;
    rig.apply();
    rig.cable (inRunStop, 1); // the +5 V rail: a held high gate
    rig.peak (1.0);
    CHECK (rig.engine.isRunning());
}

void slowAttackDelaysTheVcaPeak()
{
    Rig fast, slow;
    slow.settings.slowVcaAttack = true;
    for (auto* r : { &fast, &slow })
    {
        r->settings.knobs[vcaDecay] = 1.0f;
        r->apply();
        r->engine.press (Button::trigger);
    }
    const auto timeToHalf = [] (Rig& r)
    {
        for (int i = 0; i < (int) (0.5 * sr); ++i)
        {
            r.engine.tick();
            if (r.engine.envelopeLevel (outVcaEg) > 0.3f)
                return (double) i / sr;
        }
        return 1.0;
    };
    CHECK (timeToHalf (slow) > 5.0 * timeToHalf (fast));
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
// playing from bar 1; continuous playback across many blocks is not disturbed by the check.
void sequencerLocksToTheHostTimeline()
{
    const auto synced = [] (Rig& rig) { rig.settings.run = true; rig.settings.hostSync = true; rig.settings.hostPulsesPerQuarter = 4; rig.apply(); };
    for (int pulses : { 5, 13, 30 })
    {
        Rig fromStart, midSong;
        synced (fromStart);
        synced (midSong);
        hostPlay (fromStart.engine, 0.0, pulses * samplesPerPulse (sr) + 200);
        hostPlay (midSong.engine, pulses * 0.25, 200);
        CHECK (fromStart.engine.currentStep() == pulses % 8);
        CHECK (midSong.engine.currentStep() == pulses % 8);
    }

    Rig looped;
    synced (looped);
    hostPlay (looped.engine, 0.0, 5 * samplesPerPulse (sr) + 200);
    hostPlay (looped.engine, 0.0, 200); // the host loops back to bar 1
    CHECK (looped.engine.currentStep() == 0);

    Rig between; // landing in the gap after pulse 5: step 6 is still to come
    synced (between);
    hostPlay (between.engine, 5.6 * 0.25, 200);
    CHECK (between.engine.currentStep() == 5);
}

// A moving knob arrives as one jump per block; the output must glide, not step.
void volumeAutomationDoesNotStep()
{
    Rig rig;
    rig.settings.knobs[(size_t) cutoff] = 200.0f;
    rig.settings.knobs[(size_t) vcfEgAmt] = 0.0f;
    rig.settings.knobs[(size_t) vcaDecay] = 10.0f;
    rig.apply();
    rig.engine.press (Button::trigger);
    rig.peak (0.05);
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

// Low-pass to high-pass and back on a ringing note: a crossfade, not a jump.
void filterModeSwitchDoesNotClick()
{
    Rig rig;
    rig.settings.knobs[(size_t) vco1Freq] = 60.0f;
    rig.settings.knobs[(size_t) vco2Level] = 0.0f;
    rig.settings.knobs[(size_t) cutoff] = 300.0f;
    rig.settings.knobs[(size_t) vcfEgAmt] = 0.0f;
    rig.settings.knobs[(size_t) vcaDecay] = 10.0f;
    rig.apply();
    rig.engine.press (Button::trigger);
    rig.peak (0.05);
    float previous = rig.engine.tick();
    const float steady = largestStepOver (rig, 9600, previous);
    float switched = 0.0f;
    for (int flip = 0; flip < 20; ++flip)
    {
        rig.settings.highPass = ! rig.settings.highPass;
        rig.apply();
        switched = std::max (switched, largestStepOver (rig, 2311, previous));
    }
    CHECK (switched < steady + 0.01f);
}

// The family's retrigger check (RetriggerClick.h), with SMOOTH off as the proof that it can hear a click.
void retriggeringASoundingNoteDoesNotClick()
{
    double click[2] = {};
    for (const bool smooth : { false, true })
    {
        Rig rig;
        auto& k = rig.settings.knobs;
        k[vco1Freq] = 60.0f;
        k[cutoff] = 300.0f;
        k[vcaDecay] = 0.3f;
        for (const int off : { vco2Level, noiseLevel, vcfEgAmt, vco1EgAmt, noiseVcfMod, resonance })
            k[(size_t) off] = 0.0f;
        rig.settings.smooth = smooth;
        rig.apply();
        rig.peak (0.05); // the knobs glide to their new positions
        click[smooth] = omega::tests::retriggerClickDb (sr, [&] { return rig.engine.tick(); }, [&] { rig.engine.press (Button::trigger); });
    }
    std::printf ("retrigger click: SMOOTH off %.1f dB, on %.1f dB\n", click[0], click[1]);
    CHECK (click[1] < -45.0);
    CHECK (click[1] < click[0] - 10.0);
}

int main()
{
    retriggeringASoundingNoteDoesNotClick();
    filterModeSwitchDoesNotClick();
    volumeAutomationDoesNotStep();
    sequencerLocksToTheHostTimeline();
    silentUntilTriggeredThenDecays();
    defaultPatchIsAComfortableLevel();
    lowestVelocityIsSilent();
    harderVelocityIsLouder();
    sequencerStepsOnItsClockAndWraps();
    pitchKnobMovesTheOscillatorByOctaves();
    seqPitchModOffLeavesTheOscillatorAlone();
    trianglesAndSquaresDiffer();
    highPassRemovesTheLowEnd();
    filterSelfOscillatesAtFullResonance();
    cablesRoutePatchPoints();
    triggerOutputPulsesWhenTriggered();
    advanceButtonStepsAndTriggersWhileStopped();
    runStopJackOverridesTheButton();
    slowAttackDelaysTheVcaPeak();

    std::printf (failures == 0 ? "All DFAM engine tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
