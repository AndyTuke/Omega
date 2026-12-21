#pragma once

#include "Audio/LabyrinthParams.h"

#include <Audio/Envelope.h>
#include <Audio/Noise.h>
#include <Audio/Oscillator.h>
#include <Audio/Smoother.h>
#include <Audio/StateVariableFilter.h>
#include <Audio/Wavefolder.h>
#include <Modulation/EdgeDetector.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/Clock.h>

#include <array>

namespace omega::labyrinth
{
// The Labyrinth sound engine: it wires omega-core's building blocks together through a patch
// bay laid out like the instrument's (docs/labyrinth/design.md, "Wiring"). It has no JUCE
// dependency; the plugin shell feeds it settings and pulls one sample at a time.
// The sequencers are not written yet, so their jacks read 0 V and an automatic trigger
// (or a MIDI note) fires the envelopes instead.
class LabyrinthEngine
{
public:
    // Output jacks as numbered in the patch bay; the last four are internal sources with no jack.
    enum Output : int
    {
        outVca, outModVco, outNoise, outMixer, outEg1, outEg2, outUMix12,
        outSeq1Cv, outSeq1Trig, outSeq2Cv, outSeq2Trig, outClock,
        outRing, outTriggerBus, outVcwFeed, outVcfFeed,
        numOutputs
    };

    enum Input : int
    {
        inVco1VOct, inModVcoSync, inModVco1VOct, inBlend,
        inVcwIn, inFold, inVcwVcaCv, inVcfIn, inCutoff, inVcfVcaCv,
        inUMix1, inUMix2, inEg2Trig,
        inClock1, inBitFlip1, inClock2, inBitFlip2,
        inTrigger, inReset,
        numInputs
    };

    LabyrinthEngine();

    // Call off the audio thread. The engine rate is whatever rate the shell runs it at.
    void prepare (double engineSampleRate);

    void setSettings (const Settings& newSettings);

    // A cable choice for one input (see PatchBay). Call endCableChanges() after a batch.
    void setCable (int input, int choice) noexcept { bay.setCable (input, choice); }
    void endCableChanges() noexcept { bay.resolveIfChanged(); }

    // A MIDI note-on: transposes the VCO from middle C and fires a trigger.
    void noteOn (int midiNote) noexcept;

    // One sample of the main output, about -1 to +1.
    float tick() noexcept;

    PatchBay& patchBay() noexcept { return bay; }

private:
    static PatchBay makePatchBay();

    // Knob values after smoothing, read once per sample.
    float knob (Knob k) const noexcept { return smoothed[(size_t) k]; }

    PatchBay bay;
    Settings settings;

    double sampleRate = 48000.0;
    std::array<Smoother, numKnobs> smoothers;
    std::array<float, numKnobs> smoothed {};

    Oscillator vco, modVco;
    ToneNoise noise;
    DecayEnvelope eg1, eg2;
    Wavefolder folder;
    StateVariableFilter filter;
    InternalClock clock;
    EdgeDetector triggerEdge, eg2Edge, syncEdge;

    float keyboardOctaves = 0.0f;
    int midiPulseSamples = 0, midiPulseLength = 96;
};
} // namespace omega::labyrinth
