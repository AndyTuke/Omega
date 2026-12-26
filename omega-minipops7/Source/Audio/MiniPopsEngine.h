#pragma once

#include "Audio/MiniPopsParams.h"
#include "Audio/MiniPopsVoices.h"
#include "Audio/PedalDistortion.h"
#include "Sequencer/PatternEditing.h"

#include <Audio/DcBlocker.h>
#include <Audio/Noise.h>
#include <Audio/SmoothedKnobs.h>
#include <Audio/StateVariableFilter.h>
#include <Audio/SwitchFade.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/TransportClock.h>

#include <array>

namespace omega::minipops7
{
// The panel's switches, read from the host's parameters once per block.
struct Settings
{
    std::array<float, numKnobs> knobs {};
    bool otherSnare = false, distortionOn = false;
    bool run = true, hostSync = true;
    bool writing = false;  // MODE at WRITE: TAP records
    int instrument = 0;
};

// The jacks: a trigger input and an output for each instrument, in the panel's order.
enum Input { inTrigger1 = 0, inSync = numInstruments, numInputs };
enum Output { outVoice1 = 0, outMix = numInstruments, outClock, numOutputs };

// A preset rhythm box made programmable: thirteen struck coils and gated noises (docs/minipops7/design.md), a
// distortion pedal after them, and the family's shared drum sequencer. No JUCE here: the processor feeds it settings
// and MIDI and calls tick() once per sample at twice the host rate. The patch bay is in volts: audio +/-5 V, gates 0 to 5 V.
class MiniPopsEngine
{
public:
    MiniPopsEngine();
    static PatchBay makePatchBay();

    void prepare (double engineSampleRate);
    void setSettings (const Settings&);
    void setHostTransport (double ppq, double bpm, bool playing) noexcept;
    PatchBay& patchBay() noexcept { return bay; }
    DrumSequencer& sequencer() noexcept { return drums; }
    const DrumSequencer& sequencer() const noexcept { return drums; }

    void hit (int voice, float velocity01) noexcept;  // at the next tick
    void noteOn (int midiNote, float velocity01) noexcept;
    void noteOff (int midiNote) noexcept;
    void allNotesOff() noexcept;
    void tap() noexcept { tapped = true; }            // plays the chosen instrument, and records it when writing

    TransportClock& transport() noexcept { return clock; }
    void midiStart() noexcept { clock.midiStart(); drums.rewind(); } // the next clock plays step 1

    float tick() noexcept;

    // The General MIDI drum map; -1 for a note that is none of ours.
    static int voiceOfNote (int midiNote) noexcept;

    // For the panel's lights and the tests.
    bool isRunning() const noexcept { return running; }
    int playingStep() const noexcept { return running ? drums.playingStep() : -1; }
    float voiceValue (int voice) const noexcept { return voiceNow[(size_t) voice]; }

private:
    // A burst of the shared noise through a tuned coil.
    struct NoiseVoice
    {
        StruckCapacitor level;
        void prepare (double rate, double seconds) noexcept { level.prepare (rate, 0.0005); level.setTimeConstant (seconds); }
    };

    void strike (int voice, float velocity) noexcept;
    void playStep (const DrumSequencer::Hits&) noexcept;
    void runClock() noexcept;
    void recordTap() noexcept;

    PatchBay bay;
    Settings settings;
    SmoothedKnobs<numKnobs> knobs; // what tick() plays from
    double sampleRate = 96000.0;

    // Sound
    Ring bass, lowBongoRing, highBongoRing, congaRing, clavesRing, rimshotRing, cowbellLow, cowbellHigh;
    Rattle quijadaRattle, guiroRattle;
    WhiteNoise noise;
    std::array<NoiseVoice, 6> bursts; // cymbal 1 and 2, hi-hat, snare 1 and 2, tambourine
    StateVariableFilter cymbalCoil, hiHatCoil, snareCoil, tambourineCoil;
    float noiseGain = 1.0f;
    PedalDistortion pedal;
    SwitchFade pedalOn;
    DcBlocker centre;
    std::array<float, numVoices> pending {}, voiceNow {};
    std::array<EdgeDetector, numInstruments> triggers;
    int guiroNote = -1;

    // Time
    DrumSequencer drums;
    TransportClock clock;
    EdgeDetector clockEdge;
    int stepsPerQuarter = 4;
    int sinceStep = 0, stepSamples = 12000;
    bool running = false, tapped = false, restartWanted = false, rateChanged = false;
    int skipVoice = -1, skipStep = -1; // a tap recorded a moment early has already sounded
};
} // namespace omega::minipops7
