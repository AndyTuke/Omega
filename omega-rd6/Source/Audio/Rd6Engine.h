#pragma once

#include "Audio/Rd6Params.h"
#include "Audio/Rd6Voices.h"
#include "Sequencer/Rd6Patterns.h"

#include <Audio/DcBlocker.h>
#include <Audio/PedalDistortion.h>
#include <Audio/SeparateOutputs.h>
#include <Audio/SmoothedKnobs.h>
#include <Audio/SwitchFade.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/DrumPlayer.h>
#include <Sequencer/PulseSteps.h>
#include <Sequencer/SyncSource.h>

#include <array>

namespace omega::rd6
{
// The panel's switches, read from the host's parameters once per block.
struct Settings
{
    std::array<float, numKnobs> knobs {};
    bool writing = false;  // MODE at WRITE: TAP records; else it starts the pattern again
    int pattern = 0;
    int voice = bassDrum;  // INSTRUMENT: a Voice or accentRow
    bool distortionOn = false;
    bool run = true, hostSync = true;
    bool waitForSync = false; // steps come from SYNC IN only
    int syncRate = 0;         // of syncRates
};

// The jacks, the five on the original's front.
enum Input { inSync, numInputs };
enum Output { outSync, outLowTom, outHighTom, outMix, numOutputs };

// An analogue drum machine: ringing filters, noise and six square waves chopped by transistors (docs/rd6/design.md), a
// distortion pedal, and the family's shared drum sequencer. No JUCE here: the processor feeds it settings and MIDI and calls
// tick() once per sample at twice the host rate. The patch bay is in volts: audio +/-5 V, gates 0 to 5 V.
class Rd6Engine
{
public:
    Rd6Engine();
    static PatchBay makePatchBay();

    void prepare (double engineSampleRate);
    void setSettings (const Settings&);
    void rejoinHost() noexcept { player.rejoinHost(); }
    void setHostTransport (double ppq, double bpm, bool playing) noexcept { player.setHostTransport (ppq, bpm, playing); }
    SeparateOutputs& separateSounds() noexcept { return apart; }
    PatchBay& patchBay() noexcept { return bay; }
    DrumSequencer& sequencer() noexcept { return player.patterns(); }
    const DrumSequencer& sequencer() const noexcept { return player.patterns(); }

    // At the next tick. 1 is a plain hit, 2 one as hard as the ACCENT knob is set to.
    void hit (int voice, float strength) noexcept;
    void noteOn (int midiNote, float velocity01) noexcept;
    void tap() noexcept { tapped = true; }

    TransportClock& transport() noexcept { return player.transport(); }
    void midiStart() noexcept { player.midiStart(); }

    float tick() noexcept;

    static int voiceOfNote (int midiNote) noexcept; // -1 for a note that is none of ours
    static float strengthOf (float velocity01) noexcept;

    // For the panel's lights and the tests.
    bool isRunning() const noexcept { return player.isRunning(); }
    int playingStep() const noexcept { return player.playingStep(); }
    float voiceValue (int voice) const noexcept { return voiceNow[(size_t) voice]; }

private:
    void strike (int voice, float volts) noexcept;
    void useTap() noexcept;

    PatchBay bay;
    Settings settings;
    SmoothedKnobs<numKnobs> knobs; // what tick() plays from
    SeparateOutputs apart;
    double sampleRate = 96000.0;

    // Sound
    BassDrum kick;
    SnareDrum snareDrum;
    Toms toms;
    Metal metal;
    Cymbal crash;
    Hats hats;
    Clap hands;
    WhiteNoise noise;
    OnePole noiseTop, mixerTop;
    float noiseVolts = 0.1f, clapNoise = 1.0f;
    PedalDistortion pedal;
    SwitchFade pedalOn;
    DcBlocker centre;
    std::array<float, numVoices> pending {}, voiceNow {};

    // Time
    DrumPlayer player;
    EdgeDetector syncEdge;
    PulseSteps syncSteps;
    std::array<int, 2> gates {}; // samples left of the toms' trigger outputs
    bool tapped = false;
};
} // namespace omega::rd6
