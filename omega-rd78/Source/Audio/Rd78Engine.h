#pragma once

#include "Audio/Rd78Params.h"
#include "Audio/Rd78Voices.h"
#include "Sequencer/PatternEditing.h"
#include "Sequencer/VariationBar.h"

#include <Audio/DcBlocker.h>
#include <Audio/SmoothedKnobs.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/DrumPlayer.h>
#include <Sequencer/PulseSteps.h>

#include <array>

namespace omega::rd78
{
// Where the steps come from: the panel's SYNC setting. MIDI and USB are the two ways into the original; here both are the
// host, or a MIDI clock. A cable in SYNC IN is always listened to.
enum SyncSource { syncInternal, syncMidi, syncUsb, syncTrigger, numSyncSources };
// Pulses to the quarter note on SYNC IN, by choice; 0 is a pulse a step.
inline constexpr std::array<int, 4> syncRates { 0, 2, 24, 48 };

enum Mode { playRhythm, playPattern, writePattern, numModes };
enum FadeTime { fadeOff, fadeShort, fadeLong, numFadeTimes };
inline constexpr std::array<int, 5> variationBars { 2, 4, 8, 12, 16 };

// The panel's switches, read from the host's parameters once per block.
struct Settings
{
    std::array<float, numKnobs> knobs {};
    int mode = playRhythm;
    int rhythm = 0, pattern = 0;
    int voice = bassDrum;         // INSTRUMENT: a Voice or accentRow
    std::uint32_t muted = 0;      // a bit for each of mutedBy
    int variation = variationOff;
    bool variationAuto = true;
    int every = 1;                // of variationBars
    int fadeIn = fadeOff, fadeOut = fadeOff;
    bool run = true, hostSync = true;
    bool waitForSync = false; // steps come from SYNC IN only
    int syncRate = 0;         // of syncRates
};

// The jacks, the three on the original's front.
enum Input { inSync, numInputs };
enum Output { outSync, outMix, numOutputs };

// A preset rhythm box that can be programmed: struck filters, gated noise and gated oscillators (docs/rd78/design.md) into
// one amplifier, which the accents and the fades work, and the family's shared drum sequencer. No JUCE here: the processor
// feeds it settings and MIDI and calls tick() once per sample at twice the host rate. The patch bay is in volts: audio
// +/-5 V, gates 0 to 5 V.
class Rd78Engine
{
public:
    Rd78Engine();
    static PatchBay makePatchBay();

    void prepare (double engineSampleRate);
    void setSettings (const Settings&);
    void setHostTransport (double ppq, double bpm, bool playing) noexcept { player.setHostTransport (ppq, bpm, playing); }
    PatchBay& patchBay() noexcept { return bay; }
    DrumSequencer& sequencer() noexcept { return player.patterns(); }
    const DrumSequencer& sequencer() const noexcept { return player.patterns(); }

    void hit (int voice, float velocity01) noexcept; // at the next tick
    void noteOn (int midiNote, float velocity01) noexcept;
    void tap() noexcept { tapped = true; }           // plays the chosen instrument, and records it when writing
    void vary() noexcept { variation.want(); }       // MANUAL

    TransportClock& transport() noexcept { return player.transport(); }
    void midiStart() noexcept { player.midiStart(); variation.reset(); }

    float tick() noexcept;

    // The original's MIDI notes, and the General MIDI ones near them; -1 for a note that is none of ours.
    static int voiceOfNote (int midiNote) noexcept;

    // For the panel's lights and the tests.
    bool isRunning() const noexcept { return player.isRunning(); }
    int playingStep() const noexcept { return player.playingStep(); }
    int stepsPerQuarter() const noexcept { return sequencer().stepsPerQuarter(); }
    bool isVarying() const noexcept { return player.isRunning() && variation.isOn(); }
    float voiceValue (int voice) const noexcept { return voiceNow[(size_t) voice]; }
    float fadeValue() const noexcept { return fade; }

private:
    void strike (int voice, float velocity) noexcept;
    void play (const DrumSequencer::Hits&) noexcept;
    void playAddedVoices() noexcept;
    void recordTap() noexcept;
    bool isMuted (int voice) const noexcept { return (mutedVoices >> (voice + 1) & 1u) != 0; } // ACCENT, -1, is bit 0
    float nextFade() noexcept;

    PatchBay bay;
    Settings settings;
    SmoothedKnobs<numKnobs> knobs; // what tick() plays from
    double sampleRate = 96000.0;
    std::uint32_t mutedVoices = 0;

    // Sound
    Ring bass, conga, lowBongoRing, highBongoRing, snareDrum, rimshotRing, clavesRing;
    WhiteNoise noise;
    float noiseGain = 1.0f;
    StruckCapacitor hat, crash, crashStart, shaker, snareWires, jingles;
    Coil hissCoil, wiresCoil, jinglesCoil; // the hi-hat, cymbal and maracas share theirs
    Rattle shortScrape, longScrape;
    Cowbell bell;
    MetallicBeat metal;
    Clap hands;
    StruckCapacitor accentLift;
    DcBlocker centre;
    std::array<float, numVoices> pending {}, voiceNow {};
    float fade = 1.0f, fadeSmooth = 1.0f, fadeSmoothing = 0.01f;
    bool fadingOut = false;

    // Time
    DrumPlayer player;
    VariationBar variation;
    DrumPattern otherPattern; // what RHYTHM changes to while one of the player's own plays
    EdgeDetector syncEdge;
    PulseSteps syncSteps;
    bool tapped = false;
};
} // namespace omega::rd78
