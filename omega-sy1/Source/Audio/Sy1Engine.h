#pragma once

#include "Audio/DrumChannel.h"

#include <Audio/MicTrigger.h>
#include <Audio/SmoothedKnobs.h>
#include <Modulation/PatchBay.h>

#include <array>

namespace omega::sy1
{
// The panel, read from the host's parameters once per block.
struct Settings
{
    std::array<float, numKnobs> knobs {};
    struct Switches { int mode = modeSingle, sweep = sweepDown, lfo = lfoOff; bool sampleHold = false; };
    std::array<Switches, numChannels> channels {};
    bool notesSetPitch = false;
};

// The sockets, as they stand along the top.
enum Input { inTune1, inTrig1, inTune2, inTrig2, inMute, numInputs };
enum Output { out1, out2, outPhones, numOutputs };

// Two analogue percussion channels, struck by MIDI, the panel's buttons or a pulse at TRIG. No JUCE here: the processor
// feeds it settings and MIDI, and calls tick() once per sample at twice the host rate. The sockets are in volts.
class Sy1Engine
{
public:
    Sy1Engine();
    static PatchBay makePatchBay();

    void prepare (double engineSampleRate);
    void setSettings (const Settings&);
    PatchBay& patchBay() noexcept { return bay; }

    void hit (int channel, float velocity01) noexcept;   // at the next tick
    // The original's two ways with MIDI. As drums, note 36 strikes channel 1 and 38 channel 2 at the panel's pitch (and
    // every other note one of them). With pitch, MIDI channel 2 plays channel 2, all others channel 1, notes 21 to 84.
    void noteOn (int midiChannel, int midiNote, float velocity01) noexcept;
    void setDecayOffset (int channel, float travel) noexcept { decayOffsets[(size_t) channel] = travel; } // MIDI controllers 80 and 81
    void setMute (bool on) noexcept { muteHeld = on; }
    void choke() noexcept;

    float tick() noexcept;

    static constexpr int channelOfNote (int midiNote) noexcept { return midiNote % 4 / 2; }

    float loudness (int channel) const noexcept { return drums[(size_t) channel].loudness(); }
    bool lfoIsHigh (int channel) const noexcept { return drums[(size_t) channel].lfoIsHigh(); }

private:
    void updateControlRate() noexcept;

    PatchBay bay;
    Settings settings;
    SmoothedKnobs<numKnobs> smoothedKnobs;
    std::array<DrumChannel, numChannels> drums;
    std::array<MicTrigger, numChannels> triggers;
    std::array<float, numChannels> pendingHits {}, playedHertz {}, decayOffsets {}; // playedHertz 0: the panel's pitch
    bool muteHeld = false, muted = false;
    int controlCounter = 0;
};
} // namespace omega::sy1
