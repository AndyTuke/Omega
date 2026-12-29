#pragma once

#include "Audio/VSampleSpace.h"
#include "Audio/VSampleVoice.h"
#include "Sequencer/VSampleMemory.h"

#include <Audio/RateConverter.h>
#include <Audio/SmoothedKnobs.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/DrumPlayer.h>
#include <Sequencer/PulseSteps.h>

namespace omega::vsample
{
// The panel's switches, read from the host's parameters once per block.
struct Settings
{
    std::array<float, numKnobs> knobs {};
    int sequence = 0;
    int song = -1;               // 0 to 5: that song plays instead of the sequence
    bool run = true, hostSync = true, recording = false;
    bool syncEverySecondStep = true; // a pulse at SYNC, in and out
    std::uint32_t muted = 0;     // a bit for each part
};

enum Input { inSync, numInputs };
enum Output { outSync, outMix, numOutputs };

// A sampling drum machine: ten parts, each a sample with its own envelopes, filter and place between the ears, played by the
// family's shared drum sequencer. The sequence's sounds are read straight from the memory, so a new one needs no waiting for the
// window. It works at 31.25 kHz inside, like the original, and is brought up to the engine's rate by a clean converter. No JUCE
// here: the processor feeds it settings, samples and MIDI and calls tick() once per sample at twice the host rate.
class VSampleEngine
{
public:
    VSampleEngine();
    static PatchBay makePatchBay();

    void prepare (double engineSampleRate);
    void setSettings (const Settings&);
    void setHostTransport (double ppq, double bpm, bool playing) noexcept { player.setHostTransport (ppq, bpm, playing); }
    // Audio thread: what plays at one of the 100 places from now on. What the place had before is let go of at once.
    void setSample (int place, std::span<const std::int16_t>) noexcept;

    PatchBay& patchBay() noexcept { return bay; }
    VSampleMemory& memory() noexcept { return sounds; }
    const VSampleMemory& memory() const noexcept { return sounds; }
    DrumSequencer& sequencer() noexcept { return player.patterns(); }
    const DrumSequencer& sequencer() const noexcept { return player.patterns(); }
    TransportClock& transport() noexcept { return player.transport(); }
    void midiStart() noexcept { player.midiStart(); }

    // A pad or a note: plays the part, and records it where it falls while recording.
    void play (int part) noexcept;
    // One of the panel's knobs has been turned: heard at once, whatever was recorded for it on this step, and written down
    // for one time round while recording.
    void turn (int part, int knob, float value) noexcept;
    void stopLoops() noexcept;

    StereoSample tick() noexcept;

    bool isRunning() const noexcept { return player.isRunning(); }
    int playingStep() const noexcept { return player.playingStep(); }
    // The one whose sounds are heard, and which the panel is about.
    int currentSequence() const noexcept { return player.isRunning() ? sequencer().playingPattern() : settings.song >= 0 && sequencer().hasSong() ? sequencer().playingPattern() : settings.sequence; }
    bool isSounding (int part) const noexcept { return parts[(size_t) part].voice.isSounding(); }
    static constexpr int polyphony = 8;

private:
    static constexpr std::array<int, 4> glided { hiCut, speed, level, pan }; // heard on a sounding part, so they may not jump
    struct Part
    {
        VSampleVoice voice;
        VSampleVoice::Knobs from {}, now {}; // as the sequence or the panel has them; and gliding there
        std::array<float, numPartKnobs> to {}; // for those that move within the step
        std::uint32_t moved = 0;             // bits of knobs the sequence holds on this step
        std::array<int, numPartKnobs> toWrite {}; // steps on which each is still to be written down
        int place = 0;                       // of the sample it plays
        SwitchFade heard, sent;
    };

    void takeKnobs() noexcept;
    void takeStep (int step) noexcept;
    void strike (int part) noexcept;
    void writeMotion (int step) noexcept;
    std::array<float, 2> machineTick() noexcept;

    PatchBay bay;
    Settings settings;
    VSampleMemory sounds;
    std::array<std::span<const std::int16_t>, numPlaces> samples {};
    std::array<Part, numParts> parts;
    int sequenceNow = 0; // whose sounds are playing
    SmoothedKnobs<numKnobs> knobs;
    TankReverb tank;
    RateConverter<2> converter;
    Isolator isolator;
    float glide = 0.01f;
    double sampleRate = 96000.0;

    // Time
    DrumPlayer player;
    EdgeDetector syncEdge, stepEdge;
    PulseSteps syncSteps;
    int sinceStep = 0, stepLength = 12000; // engine samples
    int stepNow = -1;
    int syncOut = 0;                       // samples its pulse still lasts
    unsigned stepsCounted = 0;
};
} // namespace omega::vsample
