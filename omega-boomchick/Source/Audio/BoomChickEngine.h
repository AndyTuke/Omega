#pragma once

#include "Audio/BoomChickVoices.h"
#include "Sequencer/BoomChickMemory.h"

#include <Audio/SeparateOutputs.h>
#include <Audio/SmoothedKnobs.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/TrackPlayer.h>

namespace omega::boomchick
{
using Tracks = TrackSequencer<numTracks, numSaves>;

// The panel's switches, read from the host's parameters once per block.
struct Settings
{
    std::array<float, numKnobs> knobs {};
    std::array<int, 2> waves {}; // of the two drums' FM
    int song = -1;               // 0 to 15: that song plays instead of the sequence
    bool run = true, hostSync = true, recording = false, droppedOut = false;
    bool rollHeld = false, chanceHeld = false;
    std::uint32_t muted = 0;     // a bit for each track
};

enum Input { inKick, inSnare, inDrum1, inDrum2, inHats, inClock, inReset, numInputs };
enum Output { outKick, outSnare, outDrum1, outDrum2, outHats, outClock, outReset, outMix, outPhones, numOutputs };

// Five drum voices with a socket each, and the shared sequencer of tracks that go round by themselves. No JUCE here: the
// processor feeds it settings and MIDI and calls tick() once per sample at twice the host rate.
class BoomChickEngine
{
public:
    BoomChickEngine();
    static PatchBay makePatchBay();

    void prepare (double engineSampleRate);
    void setSettings (const Settings&) noexcept;
    void setHostTransport (double ppq, double bpm, bool playing) noexcept { player.setHostTransport (ppq, bpm, playing); }

    SeparateOutputs& separateSounds() noexcept { return apart; }
    PatchBay& patchBay() noexcept { return bay; }
    BoomChickMemory& memory() noexcept { return kept; }
    const BoomChickMemory& memory() const noexcept { return kept; }
    Tracks& sequences() noexcept { return player.sequences(); }
    const Tracks& sequences() const noexcept { return player.sequences(); }
    TrackPlayer<numTracks, numSaves>& sequencer() noexcept { return player; }
    const TrackPlayer<numTracks, numSaves>& sequencer() const noexcept { return player; }

    // A key or a note: strikes the drum, and records it where it falls while recording.
    void play (int track) noexcept;

    float tick() noexcept;
    // The drums struck since the last tick, but for those struck through their sockets: what MIDI OUT sends.
    std::uint32_t takeStruck() noexcept { return std::exchange (struck, 0u); }

private:
    // As the sockets are to take gates from 1 V, a more sensitive edge than the family's.
    struct Gate
    {
        bool high = false;
        bool process (float volts) noexcept
        {
            const bool was = high;
            high = high ? volts > 0.4f : volts >= 0.9f;
            return high && ! was;
        }
    };

    void strike (int track) noexcept;
    void recordHeld() noexcept;

    PatchBay bay;
    Settings settings;
    BoomChickMemory kept;
    SmoothedKnobs<numKnobs> knobs;
    SeparateOutputs apart;
    TrackPlayer<numTracks, numSaves> player;
    KickVoice kick;
    SnareVoice snare;
    std::array<DrumVoice, 2> drums { DrumVoice { 0x31u }, DrumVoice { 0x47u } };
    HatsVoice hats;
    std::array<Gate, numInputs> gates {};
    std::uint32_t struck = 0;
    int clockOut = 0, resetOut = 0; // samples their pulses still last
    double sampleRate = 96000.0;
};
} // namespace omega::boomchick
