#pragma once

#include "Audio/LabyrinthParams.h"
#include "Sequencer/GenerativeSequencer.h"

#include <Audio/DcBlocker.h>
#include <Audio/Envelope.h>
#include <Audio/Noise.h>
#include <Audio/Oscillator.h>
#include <Audio/SmoothedKnobs.h>
#include <Audio/StateVariableFilter.h>
#include <Audio/SwitchFade.h>
#include <Audio/Drift.h>
#include "Audio/VcwFolder.h"
#include <Modulation/EdgeDetector.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/Clock.h>
#include <Sequencer/TimelineLock.h>
#include <Sequencer/Quantizer.h>

#include <array>
#include <cstdint>

namespace omega::labyrinth
{
// The Labyrinth instrument: omega-core's building blocks and the two generative sequencers,
// wired together through a patch bay laid out like the original's (docs/labyrinth/design.md,
// "Wiring"). It has no JUCE dependency; the plugin shell feeds it settings and pulls one
// sample at a time.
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

    void press (Button button) noexcept;

    // A MIDI note-on: moves the quantiser's root to the note (middle C is no transposition) and,
    // while the sequencers are stopped, plays a trigger so the instrument can be played like a keyboard.
    void noteOn (int midiNote) noexcept;

    // MIDI clock, 24 pulses per quarter note, and the transport messages that go with it. While
    // pulses arrive they replace the internal and host clocks; after five seconds of silence the
    // engine goes back to them. Stop halts both sequencers (as RUN / STOP does) until Start or Continue.
    void midiClockPulse() noexcept;
    void midiStart() noexcept;
    void midiContinue() noexcept;
    void midiStop() noexcept;
    bool isMidiClockActive() const noexcept { return midiClockActive; }

    // Whether the sequencers are stepping: the RUN / STOP setting, unless MIDI has stopped them.
    bool isRunning() const noexcept { return settings.run && ! midiStopped; }

    // Where the host's transport is at the start of a block; the engine follows it sample by sample.
    void setHostTransport (double quarterNotePosition, double beatsPerMinute, bool playing) noexcept;

    // The sequencers' contents, saved with the project.
    const SequencerState& sequencerState() noexcept { return sequencers.state(); }
    void setSequencerState (const SequencerState& state) noexcept { sequencers.setState (state); }
    void rejoinHost() noexcept { timeline.rejoin(); }
    const GenerativeSequencers& getSequencers() const noexcept { return sequencers; }

    // One sample of the main output, about -1 to +1.
    float tick() noexcept;

    PatchBay& patchBay() noexcept { return bay; }

    // The jack lists on their own, for the editor to lay out and label (it never touches the live bay).
    static PatchBay makePatchBay();

private:

    // Knob values after smoothing, read once per sample.
    float knob (Knob k) const noexcept { return smoothed[(size_t) k]; }

    // The sequencer CV out for one sequencer: its held stored voltage, scaled by CV RANGE, quantised.
    float sequencerCv (int k) const noexcept;
    void stepSequencer (int k) noexcept;

    PatchBay bay;
    Settings settings;

    double sampleRate = 48000.0;
    SmoothedKnobs<numKnobs> smoothed;

    Oscillator vco, modVco;
    ToneNoise noise;
    DecayEnvelope eg1, eg2;
    CornerRounder foldSteps; // SEQ1's steps on their way to the fold amount
    VcwFolder folder;
    Drift vcoDrift, modVcoDrift;
    StateVariableFilter filter;
    DcBlocker vcwVcaInput, vcfVcaInput;

    // ORDER rewires the two paths, so it can't crossfade: the output dips to silence, the new order is
    // taken, and it comes back.
    Order orderInUse = Order::parallel;
    SwitchFade orderFade;
    bool justPrepared = true;
    EdgeDetector triggerEdge, eg2Edge, syncEdge, resetEdge;

    // Clocking and sequencing.
    InternalClock internalClock;
    HostClock hostClock;
    TimelineLock timeline;
    GenerativeSequencers sequencers;
    Quantizer quantizer;
    std::array<EdgeDetector, numSequencers> clockEdge, flipEdge;
    std::array<bool, numSequencers> flipPending {};
    std::array<int, numSequencers> triggerSamplesLeft {};
    std::array<float, numSequencers> heldVolts {};
    double hostPpq = 0.0, hostPpqPerSample = 0.0;
    bool hostPlaying = false;

    int midiPulseSamples = 0, pulseLength = 96;

    // MIDI clock: pulses counted since Start, the square wave they make, and the silence timeout.
    bool midiClockActive = false, midiStopped = false;
    int midiPulseCount = 0, samplesSinceMidiPulse = 0;
    float midiClockVolts = 0.0f;
};
} // namespace omega::labyrinth
