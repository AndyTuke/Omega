#pragma once

#include "Audio/SubharmoniconParams.h"

#include <Audio/AdEnvelope.h>
#include <Audio/DcBlocker.h>
#include <Audio/Drift.h>
#include <Audio/LadderFilter.h>
#include <Audio/Oscillator.h>
#include <Audio/SmoothedKnobs.h>
#include <Audio/SwitchFade.h>
#include <Audio/SubDivider.h>
#include <Modulation/EdgeDetector.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/TransportClock.h>
#include <Sequencer/TuningQuantizer.h>

#include <array>

namespace omega::subharmonicon
{
// The panel's switches, read from the host's parameters once per block.
struct Settings
{
    std::array<float, numKnobs> knobs {};
    std::array<int, 2> wave { 0, 0 };                   // per VCO: 0 square, 1 square with saw subs (PWM), 2 saw
    Tuning tuning = Tuning::et12;
    int seqOct = 1;                                     // index into seqOctaves
    bool assign[numSequencers][numAssigns] = { { true, false, false }, { true, false, false } };
    bool rhythmTo[numRhythms][numSequencers] = { { true, false }, { true, false }, { false, true }, { false, true } };
    int egMode = 1;                                     // 0 off, 1 on, 2 held
    bool triggerButton = false, resetButton = false;    // held while pressed
    bool xorLogic = false, drift = true, hostSync = true;
    bool smooth = true;             // envelopes with rounded corners (CornerRounder)
    int hostPulsesPerQuarter = 4;
};

enum class Button { play, next };

enum Input
{
    inVco1, inVco1Sub, inVco1Pwm, inVca, inVco2, inVco2Sub, inVco2Pwm, inCutoff, inPlay, inReset, inTrigger,
    inRhythm1, inRhythm2, inRhythm3, inRhythm4, inClock, numInputs
};
enum Output
{
    outVca, outVco1, outVco1Sub1, outVco1Sub2, outVcaEg, outVco2, outVco2Sub1, outVco2Sub2, outVcfEg,
    outSeq1, outSeq1Clk, outSeq2, outSeq2Clk, outClock, outTrigger, numOutputs
};

// A polyrhythmic sequencer synthesiser built the way the original is wired: two oscillators, each
// with two subharmonic oscillators locked to it at integer divisions; four clock dividers (the
// rhythm generators) driving two four-step sequencers; a six-channel mixer into a ladder filter and
// amplifier, each shaped by an attack-decay envelope; and a patch bay over every connection. No
// JUCE here: the processor feeds it settings and MIDI and calls tick() once per sample at twice the
// host rate. Patch bay signals are volts, as on the real jacks.
class SubharmoniconEngine
{
public:
    SubharmoniconEngine();
    static PatchBay makePatchBay();

    void prepare (double engineSampleRate);
    void setSettings (const Settings&);
    PatchBay& patchBay() noexcept { return bay; }
    const PatchBay& patchBay() const noexcept { return bay; }

    void press (Button);
    void noteOn (int midiNote) noexcept;
    void noteOff (int midiNote) noexcept;
    void allNotesOff() noexcept;
    void setHostTransport (double ppq, double bpm, bool hostPlaying) noexcept { clock.setHostTransport (ppq, bpm, hostPlaying); }
    void midiClockPulse() noexcept { clock.midiClockPulse(); }
    void midiStart() noexcept { clock.midiStart(); playing = true; resetSequencers(); }
    void midiContinue() noexcept { clock.midiContinue(); playing = true; }
    void midiStop() noexcept { clock.midiStop(); playing = false; }

    float tick() noexcept;

    // For the panel's lights and the tests.
    int currentStep (int sequencer) const noexcept { return step[(size_t) sequencer]; }
    bool isPlaying() const noexcept { return playing && transportPlays; }
    bool isSwitchedOn() const noexcept { return playing; }
    // PLAY's own state, and whether the transport lets it play now.
    void setPlaying (bool on, bool transport) noexcept;
    bool isMidiClockActive() const noexcept { return clock.isMidiClockActive(); }
    void rejoinHost() noexcept { clock.rejoin(); }
    int subDivision (int oscillator, int sub) const noexcept { return subs[(size_t) oscillator][(size_t) sub].getDivision(); }
    float sequencerVolts (int sequencer) const noexcept { return seqVolts[(size_t) sequencer]; }

private:
    void resetSequencers() noexcept;
    void advanceSequencer (int s, bool forced) noexcept;
    int rhythmDivision (int n) const noexcept;               // the division a rhythm generator is set to now
    void lockToTimeline (std::int64_t lastPulse) noexcept;   // see TimelineLock
    void refreshSequencerVolts() noexcept;
    void updateControlRate() noexcept;
    float stepKnob (int s, int stepIndex) const noexcept { return settings.knobs[(size_t) (seq1Step1 + s * stepsPerSequencer + stepIndex)]; }

    PatchBay bay;
    Settings settings;
    SmoothedKnobs<numKnobs> smoothedKnobs; // what tick() plays from
    double sampleRate = 96000.0;

    std::array<Oscillator, 2> vco;
    std::array<std::array<SubDivider, 2>, 2> subs;
    std::array<Drift, 2> drifts;
    LadderFilter filter;
    DcBlocker vcaInput;
    std::array<SwitchFade, 2> mainSaw, subSaw; // the WAVE switch, as the shapes it gives an oscillator and its subs
    AdEnvelope vcfEg, vcaEg;
    TransportClock clock;
    EdgeDetector clockEdge, playEdge, resetEdge, resetButtonEdge, triggerEdge;

    // Rhythm generators: each counts base clock pulses and passes every Nth.
    std::array<int, numRhythms> rhythmCount {};
    std::array<bool, numRhythms> rhythmPassing {};
    std::array<bool, numSequencers> seqClockHigh {};
    std::array<int, numSequencers> step {};
    std::array<bool, numSequencers> armed {};
    std::array<float, numSequencers> seqVolts {};

    bool playing = true, transportPlays = true;
    bool pendingNext = false, triggerWasHeld = false, holding = false, busWasHigh = false, egWasHeld = false;
    int seqTriggerSamples = 0, buttonTriggerSamples = 0, controlCounter = 0;
    float transpose = 0.0f;
    std::array<bool, 128> notesHeld {};
    int heldCount = 0;
};
} // namespace omega::subharmonicon
