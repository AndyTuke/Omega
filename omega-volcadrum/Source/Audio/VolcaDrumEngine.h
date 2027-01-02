#pragma once

#include "Audio/VolcaDrumLayer.h"
#include "Audio/VolcaDrumWaveGuide.h"

#include <Audio/SeparateOutputs.h>
#include <Audio/SmoothedKnobs.h>
#include <Audio/StereoSample.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/MotionSequencer.h>

#include <utility>

namespace omega::volcadrum
{
// The panel, read from the host's parameters once per block.
struct Settings
{
    std::array<Layer::Knobs, numLayers> layers {};
    std::array<int, numLayers> sounds {};
    std::array<std::array<float, numPartKnobs>, numParts> parts {};
    std::array<float, numParts> sends {};
    std::array<float, numWaveKnobs> wave {};
    std::uint32_t inSemitones = 0, muted = 0, choked = 0; // a bit for each part
    bool isString = false;
    float tempo = 120.0f, volume = 0.5f;
    int sequence = 0;
    MotionSequencer::Settings steps;

    void setKit (const Kit&) noexcept;
};

enum Input { inSync, numInputs };
enum Output { outSync, outMix, numOutputs };

// Six parts of two layers each, through a bit crusher, a folder and an overdrive of their own, into one resonator and the mix; and
// the family's sequencer, whose steps can be played by chance, cut in slices and stressed.
// No JUCE here: the processor feeds it settings and MIDI and calls tick() once per sample at twice the host rate.
class VolcaDrumEngine
{
public:
    VolcaDrumEngine();
    static PatchBay makePatchBay();

    void prepare (double engineSampleRate);
    void setSettings (const Settings&) noexcept;

    SeparateOutputs& separateSounds() noexcept { return apart; }
    PatchBay& patchBay() noexcept { return bay; }
    MotionSequencer& motionSequencer() noexcept { return sequence; }
    DrumSequencer& sequencer() noexcept { return sequence.patterns(); }

    // A pad or a note: strikes the part, and records it where it falls while recording.
    void play (int part, float strength = 1.0f) noexcept;
    void silence() noexcept;

    StereoSample tick() noexcept;
    std::uint32_t takeStruck() noexcept { return std::exchange (struck, 0u); } // the parts struck since it was last asked

private:
    struct Roll { int left = 0, every = 1, until = 0; float strength = 1.0f; }; // the slices of a step still to come

    void readKnobs() noexcept;
    void playStep() noexcept;
    void strike (std::uint32_t parts, const std::array<float, numParts>& strengths) noexcept;
    static float shaped (float in, const float* knobs) noexcept;

    PatchBay bay;
    Settings settings;
    MotionSequencer sequence { numSequences, numVoices, numMotionKnobs, 0u };
    std::array<Layer, numLayers> layers;
    std::array<Layer::Knobs, numLayers> layerNow {}; // as recorded, or as set
    std::array<float, numLayers> semitones {};
    std::array<Roll, numParts> rolls {};
    std::array<SwitchFade, numParts> heard;
    std::array<Smoother, numParts> sends;
    SmoothedKnobs<(std::size_t) (numParts * numPartKnobs + 1)> knobs; // the parts', and VOLUME
    SeparateOutputs apart;
    WaveGuide guide;
    std::uint32_t struck = 0;
    double sampleRate = 96000.0;
    int readEvery = 8, untilRead = 0;
};
} // namespace omega::volcadrum
