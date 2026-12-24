#pragma once

#include "Audio/DfamParams.h"

#include <Audio/AdEnvelope.h>
#include <Audio/DcBlocker.h>
#include <Audio/LadderFilter.h>
#include <Audio/Noise.h>
#include <Audio/Oscillator.h>
#include <Audio/SmoothedKnobs.h>
#include <Audio/SwitchFade.h>
#include <Modulation/EdgeDetector.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/TransportClock.h>

#include <array>

namespace omega::dfam
{
// The panel's switches and buttons, read from the host's parameters once per block.
struct Settings
{
    std::array<float, numKnobs> knobs {};
    bool vco1Square = false, vco2Square = false, hardSync = false, highPass = false, slowVcaAttack = false;
    bool run = true, hostSync = true;
    bool smooth = true;             // envelopes with rounded corners (CornerRounder)
    SeqPitchMod seqPitchMod = SeqPitchMod::both;
    int hostPulsesPerQuarter = 4;
};

enum class Button { advance, trigger };

// The jacks, in panel order. Hidden outputs (no jack) carry what an input is normalled to.
enum Input
{
    inTrigger, inVcaCv, inVelocity, inVcaDecay, inExtAudio, inVcfDecay, inNoiseLevel, inVcoDecay, inVcfMod,
    inVco1Cv, inFmAmt, inVco2Cv, inTempo, inRunStop, inAdvClock, numInputs
};
enum Output
{
    outVca, outVcaEg, outVcfEg, outVcoEg, outVco1, outVco2, outTrigger, outVelocity, outPitch,
    outClock, outNoise, outSeqVelocity, numOutputs
};

// A percussion synthesiser built the way the original is wired: two oscillators, noise and a mixer
// into a 24 dB ladder filter and an amplifier, three decay envelopes triggered by an eight-step
// sequencer's clock, and a patch bay over every connection. No JUCE here: the processor feeds it
// settings and MIDI, and calls tick() once per sample at twice the host rate. All the signals on
// the patch bay are volts, as on the real jacks: audio +/-5 V, envelopes 0 to 8 V, triggers 0 to 5 V.
class DfamEngine
{
public:
    DfamEngine();
    static PatchBay makePatchBay();

    void prepare (double engineSampleRate);
    void setSettings (const Settings&);
    PatchBay& patchBay() noexcept { return bay; }
    const PatchBay& patchBay() const noexcept { return bay; }

    void press (Button);
    void noteOn (int midiNote) noexcept;
    void setHostTransport (double ppq, double bpm, bool playing) noexcept { clock.setHostTransport (ppq, bpm, playing); }
    void midiClockPulse() noexcept { clock.midiClockPulse(); }
    void midiStart() noexcept { clock.midiStart(); resetSequence(); }
    void midiContinue() noexcept { clock.midiContinue(); }
    void midiStop() noexcept { clock.midiStop(); }

    float tick() noexcept;

    // For the panel's lights and the tests.
    int currentStep() const noexcept { return step; }
    bool isRunning() const noexcept { return running; }
    bool isMidiClockActive() const noexcept { return clock.isMidiClockActive(); }
    float envelopeLevel (int egOutput) const noexcept { return bay.readOutput (egOutput) / 8.0f; }
    void resetSequence() noexcept { step = numSteps - 1; }

private:
    void updateControlRate() noexcept;
    void startEnvelopes (float velocity01) noexcept;

    PatchBay bay;
    Settings settings;
    SmoothedKnobs<numKnobs> smoothedKnobs; // what tick() plays from
    double sampleRate = 96000.0;

    Oscillator osc1, osc2;
    WhiteNoise noise;
    LadderFilter filter;
    DcBlocker vcaInput;
    SwitchFade vco1Square, vco2Square, highPass;
    AdEnvelope vcoEg, vcfEg, vcaEg;
    TransportClock clock;
    EdgeDetector clockEdge, triggerEdge, runEdge;

    int step = numSteps - 1;     // the first clock pulse moves to step 1
    bool running = true, wasRunning = true;
    float stepPitch = 0.0f, stepVelocity = 0.0f;
    float velocityScale = 1.0f;   // a harder hit rings a little longer
    float transpose = 0.0f;       // octaves, from the last MIDI note
    int manualTriggerSamples = 0, triggerOutSamples = 0, controlCounter = 0;
    bool pendingAdvance = false, pendingTrigger = false;
};
} // namespace omega::dfam
