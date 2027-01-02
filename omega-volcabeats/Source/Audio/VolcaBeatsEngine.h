#pragma once

#include "Audio/VolcaBeatsParams.h"
#include "Audio/VolcaBeatsVoices.h"

#include <Audio/SeparateOutputs.h>
#include <Audio/SmoothedKnobs.h>
#include <Audio/SwitchFade.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/MotionSequencer.h>

#include <utility>

namespace omega::volcabeats
{
// The panel, read from the host's parameters once per block.
struct Settings
{
    std::array<float, numKnobs> knobs {};
    std::array<float, numStutters> times {}, depths {}; // the knobs' travel, 0 to 1
    std::array<float, numRecorded> speeds {};
    int sequence = 0;
    MotionSequencer::Settings steps;
    bool stutterAll = false;     // GLOBAL STUTTER: every part has the one for all
    std::uint32_t muted = 0;     // a bit for each part
};

enum Input { inSync, numInputs };
enum Output { outSync, outMix, numOutputs };

// Ten drums, each with a stutter that strikes it again and again, ever softer, and the family's sequencer with recorded knobs.
// No JUCE here: the processor feeds it settings and MIDI and calls tick() once per sample at twice the host rate.
class VolcaBeatsEngine
{
public:
    VolcaBeatsEngine();
    static PatchBay makePatchBay();

    void prepare (double engineSampleRate);
    void setSettings (const Settings&) noexcept;

    SeparateOutputs& separateSounds() noexcept { return apart; }
    PatchBay& patchBay() noexcept { return bay; }
    MotionSequencer& motionSequencer() noexcept { return sequence; }
    DrumSequencer& sequencer() noexcept { return sequence.patterns(); }

    // A pad or a note: strikes the part, and records it where it falls while recording.
    void play (int part, float strength = 1.0f) noexcept;
    void stopStutter() noexcept { echoes = {}; }

    float tick() noexcept;
    std::uint32_t takeStruck() noexcept { return std::exchange (struck, 0u); } // the parts struck since it was last asked

private:
    struct Echo { float level = 0.0f; int left = 0; }; // how loud the next hit is, and the samples until it; 0: none is to come

    void strike (int part, float strength) noexcept; // and what comes after it
    void hit (int part, float strength) noexcept;    // the sound alone
    void stutter() noexcept;
    float knobOf (int part, int which) const noexcept; // of its stutter, as recorded or as set

    PatchBay bay;
    Settings settings;
    MotionSequencer sequence { numSequences, numStutters, numMotionKnobs, 1u << speed };
    SmoothedKnobs<numKnobs> knobs;
    SeparateOutputs apart;
    KickVoice kickDrum;
    SnareVoice snareDrum;
    std::array<TomVoice, 2> toms { TomVoice { 65.0f }, TomVoice { 110.0f } };
    HatsVoice hats;
    std::array<RecordedVoice, numRecorded> recorded;
    std::array<std::span<const std::uint8_t>, numRecorded> recordings;
    std::array<Echo, numParts> echoes {};
    std::array<SwitchFade, numParts> heard;
    WhiteNoise noise { 0x7A9E11u };
    std::uint32_t struck = 0;
    double sampleRate = 96000.0;
};
} // namespace omega::volcabeats
