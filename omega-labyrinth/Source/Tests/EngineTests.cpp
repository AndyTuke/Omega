// Unit tests for the Labyrinth engine: it makes sound, stays finite and bounded, and the patch
// bay's cables and normals change what it does. Plain executable, run by CTest.

#include "Audio/LabyrinthEngine.h"
#include "Audio/VcwFolder.h"

#include <Tests/RetriggerClick.h>
#include <Tests/TestSupport.h>

#include <algorithm>
#include <cmath>
#include <vector>

#include <Sequencer/Quantizer.h>

namespace
{
int failures = 0;
constexpr double rate = 96000.0;

using omega::labyrinth::LabyrinthEngine;
using omega::labyrinth::Settings;

struct Measure
{
    double rms = 0.0;
    float peak = 0.0f;
    bool finite = true;
};

Measure run (LabyrinthEngine& engine, int samples)
{
    Measure m;
    double sum = 0.0;
    for (int i = 0; i < samples; ++i)
    {
        const float x = engine.tick();
        if (! std::isfinite (x))
            m.finite = false;
        m.peak = std::max (m.peak, std::fabs (x));
        sum += (double) x * x;
    }
    m.rms = std::sqrt (sum / samples);
    return m;
}

LabyrinthEngine makeEngine (const Settings& settings)
{
    LabyrinthEngine engine;
    engine.setSettings (settings); // before prepare, so the knob smoothers start at these values
    engine.prepare (rate);
    return engine;
}

void defaultSettingsMakeSound()
{
    auto engine = makeEngine (Settings());
    const auto m = run (engine, (int) rate);
    CHECK (m.finite);
    CHECK (m.rms > 0.01);
    CHECK (m.peak <= 1.0f);
}

void zeroVolumeIsSilent()
{
    Settings s;
    s.knobs[omega::labyrinth::volume] = 0.0f;
    auto engine = makeEngine (s);
    CHECK (run (engine, (int) rate).peak == 0.0f);
}

void whenStoppedNothingSounds()
{
    Settings s;
    s.run = false;
    auto engine = makeEngine (s);
    CHECK (run (engine, (int) rate).peak == 0.0f);
}

void aMidiNoteTriggersTheSoundWhileStopped()
{
    Settings s;
    s.run = false;
    auto engine = makeEngine (s);
    engine.noteOn (60);
    CHECK (run (engine, (int) rate / 2).rms > 0.01);
}

void everyOrderStaysFiniteAndBoundedAtExtremeSettings()
{
    using namespace omega::labyrinth;
    for (auto order : { Order::parallel, Order::vcwToVcf, Order::vcfToVcw })
    {
        Settings s;
        s.order = order;
        for (int i = 0; i < numKnobs; ++i)
            s.knobs[(size_t) i] = knobSpecs[(size_t) i].max;
        s.knobs[resonance] = 1.0f;
        s.knobs[tempo] = 30.0f;

        auto engine = makeEngine (s);
        const auto m = run (engine, (int) rate * 2);
        CHECK (m.finite);
        CHECK (m.peak <= 1.0f);
    }
}

void theOrderSwitchChangesTheSound()
{
    using namespace omega::labyrinth;
    Settings parallel, series;
    for (auto* s : { &parallel, &series })
    {
        s->knobs[vcoLvl] = 0.9f;
        s->knobs[vcwFold] = 0.8f;
        s->knobs[blend] = 0.5f;
        s->knobs[vcfCutoff] = 600.0f;
    }
    series.order = Order::vcwToVcf;

    auto a = makeEngine (parallel);
    auto b = makeEngine (series);
    const auto ma = run (a, (int) rate), mb = run (b, (int) rate);
    CHECK (std::fabs (ma.rms - mb.rms) > 0.001);
}

void aCableOverridesANormalAndNormalledAgainRestoresIt()
{
    using namespace omega::labyrinth;
    Settings s;
    s.knobs[vcwEg1Amt] = 1.0f;
    s.knobs[vcoLvl] = 0.9f;

    auto reference = makeEngine (s);
    const auto normalled = run (reference, (int) rate);

    // Tie FOLD to the 0 V rail (choice 1 = 0 V): the envelope no longer folds the wave.
    auto cabled = makeEngine (s);
    cabled.setCable (LabyrinthEngine::inFold, 1);
    cabled.endCableChanges();
    const auto open = run (cabled, (int) rate);
    CHECK (std::fabs (open.rms - normalled.rms) > 0.001);

    cabled.setCable (LabyrinthEngine::inFold, 0);
    cabled.endCableChanges();
    run (cabled, 10);
    CHECK (cabled.patchBay().read (LabyrinthEngine::inFold) == cabled.patchBay().readOutput (LabyrinthEngine::outEg1));
}

void theTriggerJackCanBeHeldOffWithAZeroVoltCable()
{
    Settings s; // running, so the sequencers fire the envelopes
    auto engine = makeEngine (s);
    engine.setCable (LabyrinthEngine::inTrigger, 1); // 0 V rail replaces the trigger bus
    engine.endCableChanges();
    CHECK (run (engine, (int) rate).peak == 0.0f);
}

void clockTwoFollowsClockOneUntilItHasItsOwnCable()
{
    auto engine = makeEngine (Settings());
    run (engine, 5000);
    auto& bay = engine.patchBay();
    CHECK (bay.read (LabyrinthEngine::inClock2) == bay.read (LabyrinthEngine::inClock1));

    engine.setCable (LabyrinthEngine::inClock1, 2); // choice 2 is the +5 V rail
    engine.endCableChanges();
    run (engine, 10);
    CHECK (bay.read (LabyrinthEngine::inClock1) == 5.0f);
    CHECK (bay.read (LabyrinthEngine::inClock2) == 5.0f);
}

// Count rising edges of one output jack over a stretch of samples.
int risingEdgesOn (LabyrinthEngine& engine, LabyrinthEngine::Output output, int samples)
{
    omega::EdgeDetector edge;
    int edges = 0;
    for (int i = 0; i < samples; ++i)
    {
        engine.tick();
        if (edge.process (engine.patchBay().readOutput (output)))
            ++edges;
    }
    return edges;
}

void theSequencerFiresTriggersAtTheTempo()
{
    // The factory pattern has four of eight steps on, so 5 steps a second gives 2.5 triggers a second.
    auto engine = makeEngine (Settings());
    const int edges = risingEdgesOn (engine, LabyrinthEngine::outSeq1Trig, (int) rate * 8);
    CHECK (edges >= 18 && edges <= 22);
}

void stoppingStopsTheSequencers()
{
    Settings s;
    s.run = false;
    auto engine = makeEngine (s);
    CHECK (risingEdgesOn (engine, LabyrinthEngine::outSeq1Trig, (int) rate * 2) == 0);
    CHECK (risingEdgesOn (engine, LabyrinthEngine::outSeq2Trig, (int) rate * 2) == 0);
}

void theSequencerVoltageMovesThePitchAndIsQuantised()
{
    using namespace omega::labyrinth;
    Settings s; // default scale is Major, CV range 0.25
    s.knobs[seq1CvRange] = 1.0f;
    auto engine = makeEngine (s);

    std::vector<float> seen;
    bool everyNoteInScale = true;
    const unsigned major = omega::scaleTable[(size_t) omega::Scale::major].noteMask;
    for (int i = 0; i < (int) rate * 4; ++i)
    {
        engine.tick();
        const float cv = engine.patchBay().readOutput (LabyrinthEngine::outSeq1Cv);
        const float semitones = cv * 12.0f;
        const float rounded = std::round (semitones);
        const int pitchClass = ((int) rounded % 12 + 12) % 12;
        if (std::fabs (semitones - rounded) > 1.0e-3f || ! (major & (1u << pitchClass)))
            everyNoteInScale = false;
        if (std::find (seen.begin(), seen.end(), cv) == seen.end())
            seen.push_back (cv);
    }
    CHECK (everyNoteInScale);
    CHECK (seen.size() >= 3); // the sequence visits several different notes
}

void aSilentStepLeavesTheCvWhereItWas()
{
    auto engine = makeEngine (Settings());
    float last = 0.0f;
    int holdsAcrossSilentSteps = 0;
    // Step length is 0.2 s; sample the CV every 0.05 s and count how often it stays put.
    for (int i = 0; i < (int) rate * 4; ++i)
    {
        engine.tick();
        if (i % (int) (rate * 0.05) == 0)
        {
            const float cv = engine.patchBay().readOutput (LabyrinthEngine::outSeq1Cv);
            if (cv == last)
                ++holdsAcrossSilentSteps;
            last = cv;
        }
    }
    CHECK (holdsAcrossSilentSteps > 20);
}

void clearingTheSequencesSilencesThem()
{
    auto engine = makeEngine (Settings());
    engine.press (omega::labyrinth::Button::clear);
    CHECK (risingEdgesOn (engine, LabyrinthEngine::outSeq1Trig, (int) rate * 2) == 0);
    CHECK (risingEdgesOn (engine, LabyrinthEngine::outSeq2Trig, (int) rate * 2) == 0);
}

// A BIT FLIP let go again before a step comes still turns that step on, running or not.
void aQuickBitFlipCounts()
{
    using omega::labyrinth::Button;
    for (const bool runs : { true, false })
    {
        Settings s;
        s.run = runs;
        auto engine = makeEngine (s);
        engine.press (Button::clear);
        s.bitFlipHeld[0] = true;
        engine.setSettings (s);
        s.bitFlipHeld[0] = false;
        engine.setSettings (s);
        s.run = true;
        engine.setSettings (s);
        CHECK (risingEdgesOn (engine, LabyrinthEngine::outSeq1Trig, (int) rate * 4) > 0);
    }
}

void theBufferRestoresAClearedPattern()
{
    using omega::labyrinth::Button;
    auto engine = makeEngine (Settings());
    engine.press (Button::bufferSave);
    engine.press (Button::clear);
    engine.press (Button::bufferRecall);
    CHECK (risingEdgesOn (engine, LabyrinthEngine::outSeq1Trig, (int) rate * 4) > 5);
}

void egTrigMixChoosesWhichSequencerFiresTheEnvelopes()
{
    using namespace omega::labyrinth;
    auto firstEnvelopePeak = [] (float mixKnob, bool clearSeq2)
    {
        Settings s;
        s.knobs[egTrigMix] = mixKnob;
        auto engine = makeEngine (s);
        if (clearSeq2)
            engine.press (Button::clear);
        float peak = 0.0f;
        for (int i = 0; i < (int) rate * 2; ++i)
        {
            engine.tick();
            peak = std::max (peak, engine.patchBay().readOutput (LabyrinthEngine::outEg1));
        }
        return peak;
    };
    // Both sequencers are cleared by the button, so only an empty pattern remains: nothing fires.
    CHECK (firstEnvelopePeak (0.0f, true) == 0.0f);
    // With the factory pattern the SEQ1 side fires EG1; muting SEQ1 (mix fully right) still hears SEQ2.
    CHECK (firstEnvelopePeak (0.0f, false) > 1.0f);
    CHECK (firstEnvelopePeak (1.0f, false) > 1.0f);
}

void hostSyncFollowsTheHostTransport()
{
    using namespace omega::labyrinth;
    Settings s;
    s.hostSync = true;
    s.hostPulsesPerQuarter = 4;
    auto engine = makeEngine (s);

    engine.setHostTransport (0.0, 120.0, true); // 2 quarter notes a second, 4 pulses each: 8 a second
    const int playing = risingEdgesOn (engine, LabyrinthEngine::outClock, (int) rate);
    CHECK (playing >= 7 && playing <= 9);

    engine.setHostTransport (4.0, 120.0, false);
    CHECK (risingEdgesOn (engine, LabyrinthEngine::outClock, (int) rate) == 0);
}

void aMidiNoteTransposesTheQuantisedCv()
{
    using namespace omega::labyrinth;
    Settings s;
    s.knobs[seq1CvRange] = 0.0f; // the stored voltages are scaled to nothing, so the CV is 0 V (C)
    auto engine = makeEngine (s);
    engine.noteOn (66); // root F#: the major scale has no C, so C snaps to the lower neighbour, B
    float cv = 0.0f;
    for (int i = 0; i < (int) rate / 2; ++i)
    {
        engine.tick();
        cv = engine.patchBay().readOutput (LabyrinthEngine::outSeq1Cv);
    }
    CHECK (std::fabs (cv + 1.0f / 12.0f) < 1.0e-4f);
}

// Patching has to reach the signal flow: for every input jack, a cable from a live source must change
// what the part of the instrument that jack feeds produces, compared with the input tied to 0 V.
void everyInputJackIsReadByTheSignalFlow()
{
    using namespace omega::labyrinth;
    using E = LabyrinthEngine;

    struct Case { int input; int observed; bool gateLike; };
    const Case cases[] =
    {
        { E::inVco1VOct, E::outMixer, false },   { E::inModVcoSync, E::outModVco, true },
        { E::inModVco1VOct, E::outModVco, false },{ E::inBlend, E::outVca, false },
        { E::inVcwIn, E::outVca, false },        { E::inFold, E::outVca, false },
        { E::inVcwVcaCv, E::outVca, false },     { E::inVcfIn, E::outVca, false },
        { E::inCutoff, E::outVca, false },       { E::inVcfVcaCv, E::outVca, false },
        { E::inUMix1, E::outUMix12, false },     { E::inUMix2, E::outUMix12, false },
        { E::inEg2Trig, E::outEg2, true },       { E::inClock1, E::outSeq1Trig, true },
        { E::inBitFlip1, E::outSeq1Trig, true }, { E::inClock2, E::outSeq2Trig, true },
        { E::inBitFlip2, E::outSeq2Trig, true }, { E::inTrigger, E::outEg1, true },
        { E::inReset, E::outSeq1Trig, true },
    };
    static_assert (std::size (cases) == E::numInputs);

    const auto trace = [] (int input, int observed, int choice)
    {
        Settings s;
        s.knobs[vcwEg1Amt] = 1.0f;
        s.knobs[vcfEg1Amt] = 1.0f;
        s.knobs[vcoLvl] = 0.9f;
        s.knobs[modVcoLvl] = 0.5f;
        s.knobs[modVcoFreq] = 7.0f;
        auto engine = makeEngine (s);
        engine.setCable (input, choice);
        engine.endCableChanges();
        std::vector<float> samples;
        for (int i = 0; i < (int) rate * 2; ++i)
        {
            engine.tick();
            samples.push_back (engine.patchBay().readOutput (observed));
        }
        return samples;
    };

    for (const auto& c : cases)
    {
        const int source = c.gateLike ? E::outClock : E::outNoise;
        const auto tiedOff = trace (c.input, c.observed, 1); // 0 V rail
        const auto patched = trace (c.input, c.observed, 3 + source);

        double difference = 0.0;
        for (size_t i = 0; i < tiedOff.size(); ++i)
            difference += std::fabs (tiedOff[i] - patched[i]);
        if (! (difference > 0.01))
            std::printf ("input %d (%s) has no effect when patched\n", c.input, E::makePatchBay().input (c.input).label.c_str());
        CHECK (difference > 0.01);
    }
}

// Run for `samples`, sending one MIDI clock pulse every `samplesPerPulse`, counting rising edges on an output.
int risingEdgesWithMidiClock (LabyrinthEngine& engine, LabyrinthEngine::Output output, int samples, int samplesPerPulse)
{
    omega::EdgeDetector edge;
    int edges = 0;
    for (int i = 0; i < samples; ++i)
    {
        if (i % samplesPerPulse == 0)
            engine.midiClockPulse();
        engine.tick();
        if (edge.process (engine.patchBay().readOutput (output)))
            ++edges;
    }
    return edges;
}

void midiClockDrivesTheSequencersInPlaceOfTheInternalClock()
{
    using namespace omega::labyrinth;
    Settings s;
    s.knobs[tempo] = 0.25f;        // the internal clock would give a step every four seconds
    s.hostPulsesPerQuarter = 4;    // 6 pulses a step; 48 pulses a second (120 BPM) is 8 steps a second
    auto engine = makeEngine (s);

    const int clockEdges = risingEdgesWithMidiClock (engine, LabyrinthEngine::outClock, (int) rate * 2, (int) rate / 48);
    CHECK (engine.isMidiClockActive());
    CHECK (clockEdges >= 14 && clockEdges <= 18);
}

void theClockRevertsAfterFiveSecondsOfMidiSilence()
{
    using namespace omega::labyrinth;
    Settings s; // internal tempo 5 steps a second
    auto engine = makeEngine (s);
    risingEdgesWithMidiClock (engine, LabyrinthEngine::outClock, (int) rate / 4, (int) rate / 48);
    CHECK (engine.isMidiClockActive());

    run (engine, (int) (rate * 4.0));
    CHECK (engine.isMidiClockActive());
    run (engine, (int) (rate * 1.5));
    CHECK (! engine.isMidiClockActive());

    const int edges = risingEdgesOn (engine, LabyrinthEngine::outClock, (int) rate);
    CHECK (edges >= 4 && edges <= 6);
}

void midiStopHaltsTheSequencersAndStartRestartsThemFromStepOne()
{
    using namespace omega::labyrinth;
    Settings s;
    s.hostPulsesPerQuarter = 4;
    auto engine = makeEngine (s);

    risingEdgesWithMidiClock (engine, LabyrinthEngine::outClock, (int) rate, (int) rate / 48);
    engine.midiStop();
    CHECK (! engine.isRunning());
    CHECK (risingEdgesWithMidiClock (engine, LabyrinthEngine::outSeq1Trig, (int) rate, (int) rate / 48) == 0);

    risingEdgesOn (engine, LabyrinthEngine::outClock, (int) rate * 6); // the clock goes away: still stopped
    CHECK (! engine.isMidiClockActive() && ! engine.isRunning());

    engine.midiStart();
    CHECK (engine.isRunning());
    CHECK (engine.getSequencers().playHead (0) == 0);
    CHECK (risingEdgesWithMidiClock (engine, LabyrinthEngine::outSeq1Trig, (int) rate * 2, (int) rate / 48) > 0);
}

void theResetJackRecallsTheBufferOnlyWhenAsked()
{
    using namespace omega::labyrinth;
    const auto afterReset = [] (bool recalls)
    {
        Settings s;
        s.resetRecallsBuffer = recalls;
        auto engine = makeEngine (s);
        engine.press (Button::bufferSave);
        engine.press (Button::clear);
        engine.setCable (LabyrinthEngine::inReset, 3 + LabyrinthEngine::outClock); // the clock pulses RESET
        engine.endCableChanges();
        run (engine, (int) rate);
        return engine.getSequencers().bankBit (0, 2); // a step the factory pattern has on
    };
    CHECK (afterReset (true));
    CHECK (! afterReset (false));
}

// Each ORDER position must change what the side of BLEND it reroutes produces: VCF > VCW changes the
// folder side (fully left), VCW > VCF changes the filter side (fully right).
void everyOrderPositionReroutesItsSide()
{
    using namespace omega::labyrinth;
    const auto trace = [] (Order order, float blendKnob)
    {
        Settings s;
        s.knobs[vcoLvl] = 0.9f;
        s.knobs[vcwFold] = 0.6f;
        s.knobs[vcfCutoff] = 400.0f;
        s.knobs[blend] = blendKnob;
        s.order = order;
        auto engine = makeEngine (s);
        std::vector<float> out;
        for (int i = 0; i < (int) rate; ++i)
            out.push_back (engine.tick());
        return out;
    };
    const auto difference = [] (const std::vector<float>& a, const std::vector<float>& b)
    {
        double d = 0.0;
        for (size_t i = 0; i < a.size(); ++i)
            d += std::fabs (a[i] - b[i]);
        return d / (double) a.size();
    };

    const double folderSide = difference (trace (Order::parallel, 0.0f), trace (Order::vcfToVcw, 0.0f));
    const double filterSide = difference (trace (Order::parallel, 1.0f), trace (Order::vcwToVcf, 1.0f));
    std::printf ("order: folder side changes by %.5f, filter side by %.5f\n", folderSide, filterSide);
    CHECK (folderSide > 0.002);
    CHECK (filterSide > 0.002);
}

// The VCW: near-clean at zero fold (a touch of colour), two folds then saturation, never beyond full scale.
void theVcwFoldsTwiceThenSaturates()
{
    using omega::labyrinth::VcwFolder;
    CHECK (std::fabs (VcwFolder::curve (0.1) - 0.1) < 0.02);           // small signals pass almost unchanged
    CHECK (VcwFolder::curve (1.0) < 1.0 && VcwFolder::curve (1.0) > 0.7); // full scale is gently squashed

    // Count the turning points of the curve from 0 upwards: two folds give two of them, and after
    // the second the curve flattens out instead of turning again.
    int turns = 0;
    double previousSlope = VcwFolder::curve (0.01) - VcwFolder::curve (0.0);
    double maxAbs = 0.0;
    for (double u = 0.01; u < 60.0; u += 0.01)
    {
        const double slope = VcwFolder::curve (u + 0.01) - VcwFolder::curve (u);
        if ((slope > 0.0) != (previousSlope > 0.0) && std::fabs (slope) > 1.0e-9)
            ++turns;
        previousSlope = slope;
        maxAbs = std::max (maxAbs, std::fabs (VcwFolder::curve (u)));
    }
    CHECK (turns == 2);
    CHECK (maxAbs <= 1.0 + 1.0e-9);
}
} // namespace

// Plays the engine the way a host does: the transport position handed over every 512 samples,
// at 120 BPM, starting at startPpq. At 4 pulses per quarter one pulse lasts an eighth of a second.
template <typename Engine>
void hostPlay (Engine& engine, double startPpq, int samples, double bpm = 120.0)
{
    const double ppqPerSample = bpm / 60.0 / rate;
    for (int done = 0; done < samples; done += 512)
    {
        engine.setHostTransport (startPpq + done * ppqPerSample, bpm, true);
        for (int i = 0; i < std::min (512, samples - done); ++i)
            engine.tick();
    }
}
constexpr int samplesPerPulse (double rate) { return (int) (rate / 8.0); }

// Starting the host mid-song lands both play heads on the step they would have reached from bar 1.
void sequencersLockToTheHostTimeline()
{
    using namespace omega::labyrinth;
    Settings s;
    s.hostSync = true;
    s.hostPulsesPerQuarter = 4;
    for (int pulses : { 5, 11, 26 })
    {
        auto fromStart = makeEngine (s);
        auto midSong = makeEngine (s);
        hostPlay (fromStart, 0.0, pulses * samplesPerPulse (rate) + 200);
        hostPlay (midSong, pulses * 0.25, 200);
        for (int k = 0; k < 2; ++k)
        {
            CHECK (midSong.sequencerState().lastPlayed[(size_t) k] == fromStart.sequencerState().lastPlayed[(size_t) k]);
            CHECK (midSong.sequencerState().lastPlayed[(size_t) k] == pulses % 8);
        }
    }
}

// A tempo change while playing neither repeats nor skips a step, and a change of STEPS / BEAT re-locks both
// sequencers to where the new rate puts them.
void sequencersStayLockedThroughTempoAndRateChanges()
{
    using namespace omega::labyrinth;
    Settings s;
    s.hostSync = true;
    s.hostPulsesPerQuarter = 4;
    auto engine = makeEngine (s);
    const int second = (int) rate;
    hostPlay (engine, 0.0, second + 200);          // 2 quarters, and pulse 8 has just played
    const double at = (second + 200) * 2.0 / rate;
    int steps = 0;
    bool wasHigh = engine.patchBay().readOutput (LabyrinthEngine::outClock) > 2.5f;
    engine.setHostTransport (at, 180.0, true);
    for (int i = 0; i < second; ++i)               // 3 quarters at 180: pulses 9 to 20
    {
        if (i > 0 && i % 512 == 0)
            engine.setHostTransport (at + i * 3.0 / rate, 180.0, true);
        engine.tick();
        const bool high = engine.patchBay().readOutput (LabyrinthEngine::outClock) > 2.5f;
        steps += high && ! wasHigh ? 1 : 0;
        wasHigh = high;
    }
    CHECK (steps == 12);
    for (int k = 0; k < 2; ++k)
        CHECK (engine.sequencerState().lastPlayed[(size_t) k] == 20 % 8);

    s.hostPulsesPerQuarter = 2;
    engine.setSettings (s);
    hostPlay (engine, 5.5, 200, 180.0);            // pulse 11 at the new rate
    for (int k = 0; k < 2; ++k)
        CHECK (engine.sequencerState().lastPlayed[(size_t) k] == 11 % 8);
}

// ORDER rewires the two paths while a note rings: the output dips rather than jumping.
void orderSwitchDoesNotClick()
{
    using namespace omega::labyrinth;
    Settings s;
    s.knobs[eg2Decay] = 5.0f;
    s.knobs[vcwFold] = 0.8f;
    s.knobs[vcfCutoff] = 500.0f;
    s.knobs[vcoFreq] = 60.0f;
    s.knobs[vcoSeq1Amt] = 0.0f;
    s.knobs[vcoEg1Amt] = 0.0f;
    const auto largestStep = [&s] (bool flip)
    {
        s.order = Order::parallel;
        auto engine = makeEngine (s);
        float previous = 0.0f, largest = 0.0f;
        for (int i = 0; i < (int) rate; ++i)
        {
            if (flip && i % 4801 == 4800)
            {
                s.order = s.order == Order::parallel ? Order::vcfToVcw : Order::parallel;
                engine.setSettings (s);
            }
            const float v = engine.tick();
            largest = std::max (largest, std::fabs (v - previous));
            previous = v;
        }
        return largest;
    };
    // The other order folds a different signal, so it has steeper slopes of its own.
    CHECK (largestStep (true) < 3.0f * largestStep (false) + 0.01f);
}

// BIAS pushes the fold off centre; that must not reach the output, or every hit would thump.
void biasStaysCentred()
{
    using namespace omega::labyrinth;
    Settings s;
    s.knobs[vcwBias] = 0.6f;
    s.knobs[blend] = 0.0f;
    s.knobs[vcwFold] = 0.0f;
    s.knobs[vcwEg1Amt] = 0.0f;
    s.knobs[eg2Decay] = 5.0f;
    auto engine = makeEngine (s);
    double sum = 0.0;
    for (int i = 0; i < (int) rate; ++i)
        sum += engine.tick();
    CHECK (std::fabs (sum / rate) < 0.01);
}

// The family's retrigger check (RetriggerClick.h), with SMOOTH off as the proof that it can hear a click.
void retriggeringASoundingNoteDoesNotClick()
{
    double click[2] = {};
    for (const bool smooth : { false, true })
    {
        using namespace omega::labyrinth;
        Settings s;
        s.run = false;
        s.smooth = smooth;
        s.knobs[vcoFreq] = 60.0f;
        s.knobs[blend] = 1.0f;
        s.knobs[vcfCutoff] = 300.0f;
        s.knobs[eg2Decay] = 0.3f;
        for (const int off : { vcfEg1Amt, vcfSeq2Amt, vcoEg1Amt, vcoSeq1Amt, modVcoFmAmt, noiseLvl, modVcoLvl, ringModLvl, resonance })
            s.knobs[(size_t) off] = 0.0f;
        auto engine = makeEngine (s);
        click[smooth] = omega::tests::retriggerClickDb (rate, [&] { return engine.tick(); }, [&] { engine.noteOn (60); });
    }
    std::printf ("retrigger click: SMOOTH off %.1f dB, on %.1f dB\n", click[0], click[1]);
    CHECK (click[1] < -45.0);
    CHECK (click[1] < click[0] - 10.0);
}

// SEQ1 stepping the fold amount while a note rings, the volume held open so only the fold moves.
void foldStepsDoNotClick()
{
    using namespace omega::labyrinth;
    double click[2] = {};
    for (const bool smooth : { false, true })
    {
        Settings s;
        s.smooth = smooth;
        s.knobs[vcoFreq] = 60.0f;
        s.knobs[blend] = 0.0f;
        s.knobs[vcwFold] = 0.2f;
        s.knobs[vcwSeq1Amt] = 0.3f;
        s.knobs[tempo] = 8.0f;
        for (const int off : { vcwEg1Amt, vcoEg1Amt, vcoSeq1Amt, modVcoFmAmt, noiseLvl, modVcoLvl, ringModLvl })
            s.knobs[(size_t) off] = 0.0f;
        auto engine = makeEngine (s);
        engine.setCable (LabyrinthEngine::inVcwVcaCv, 2); // the +5 V rail
        engine.endCableChanges();
        click[smooth] = omega::tests::retriggerClickDb (rate, [&] { return engine.tick(); }, [] {});
    }
    std::printf ("fold step click: SMOOTH off %.1f dB, on %.1f dB\n", click[0], click[1]);
    CHECK (click[1] < click[0] - 10.0);
}

int main()
{
    foldStepsDoNotClick();
    retriggeringASoundingNoteDoesNotClick();
    biasStaysCentred();
    orderSwitchDoesNotClick();
    sequencersLockToTheHostTimeline();
    sequencersStayLockedThroughTempoAndRateChanges();
    defaultSettingsMakeSound();
    zeroVolumeIsSilent();
    whenStoppedNothingSounds();
    aMidiNoteTriggersTheSoundWhileStopped();
    everyOrderStaysFiniteAndBoundedAtExtremeSettings();
    theOrderSwitchChangesTheSound();
    everyOrderPositionReroutesItsSide();
    theVcwFoldsTwiceThenSaturates();
    aCableOverridesANormalAndNormalledAgainRestoresIt();
    theTriggerJackCanBeHeldOffWithAZeroVoltCable();
    clockTwoFollowsClockOneUntilItHasItsOwnCable();
    theSequencerFiresTriggersAtTheTempo();
    stoppingStopsTheSequencers();
    theSequencerVoltageMovesThePitchAndIsQuantised();
    aSilentStepLeavesTheCvWhereItWas();
    clearingTheSequencesSilencesThem();
    aQuickBitFlipCounts();
    theBufferRestoresAClearedPattern();
    egTrigMixChoosesWhichSequencerFiresTheEnvelopes();
    hostSyncFollowsTheHostTransport();
    aMidiNoteTransposesTheQuantisedCv();
    everyInputJackIsReadByTheSignalFlow();
    midiClockDrivesTheSequencersInPlaceOfTheInternalClock();
    theClockRevertsAfterFiveSecondsOfMidiSilence();
    midiStopHaltsTheSequencersAndStartRestartsThemFromStepOne();
    theResetJackRecallsTheBufferOnlyWhenAsked();

    std::printf (failures == 0 ? "All Labyrinth engine tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
