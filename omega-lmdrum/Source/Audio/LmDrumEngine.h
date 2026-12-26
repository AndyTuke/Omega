#pragma once

#include "Audio/LmDrumParams.h"
#include "Audio/LmDrumRecordings.h"

#include <Audio/DcBlocker.h>
#include <Audio/LadderFilter.h>
#include <Audio/SmoothedKnobs.h>
#include <Audio/SteppedSample.h>
#include <Modulation/EdgeDetector.h>
#include <Modulation/PatchBay.h>

#include <array>

namespace omega::lmdrum
{
struct Settings
{
    std::array<float, numKnobs> knobs {};
};

// The jacks: a trigger input for each voice, the original's two tuning inputs, and an output for each mixer channel.
enum Input { inTrigger1 = 0, inSnareCv = numVoices, inTomCv, numInputs };
enum Output { outChannel1 = 0, outMix = numChannels, numOutputs };

// A digital drum machine of 1982, built as its circuit is (docs/lmdrum/design.md): recordings in memory chips, stepped
// through by counters into 8-bit companding converters, then what little analogue circuitry each drum has. Ten drums can
// sound at once: snare and sidestick share one counter, the toms and congas another, the two hi-hats a third.
// No JUCE here: the processor feeds it settings and MIDI and calls tick() once per sample at twice the host rate. The
// patch bay is in volts: audio +/-5 V, as at the original's converters, gates 0 to 5 V.
class LmDrumEngine
{
public:
    LmDrumEngine();
    static PatchBay makePatchBay();

    void prepare (double engineSampleRate);
    void setSettings (const Settings&);
    PatchBay& patchBay() noexcept { return bay; }

    void hit (int voice, float velocity01) noexcept; // at the next tick
    void noteOn (int midiNote, float velocity01) noexcept;

    float tick() noexcept;

    // The note numbers of Behringer's version, and their General MIDI neighbours; -1 for a note that is none of ours.
    static int voiceOfNote (int midiNote) noexcept;

    float channelValue (int channel) const noexcept { return channelNow[(size_t) channel]; }

private:
    // A counter and the converter it feeds.
    struct Core
    {
        SteppedSample player;
        int channel = 0;
        float level = 0.0f;
    };
    enum CoreIndex { bassCore, hatCore, rideCore, crashCore, cabasaCore, tambourineCore, cowbellCore, clapsCore, snareCore, tomCore, numCores };

    // The filter that lets a hit's attack through and closes on the hiss behind it.
    struct ClosingFilter
    {
        LadderFilter filter;
        double picofarads = 150.0, charge = 0.0, charging = 0.01, emptying = 0.0001;
        int hitSamples = 0, hitLeft = 0;

        void prepare (double sampleRate, double capacitor) noexcept;
        void hit() noexcept;
        float process (float in) noexcept;
    };

    void strike (int voice, float velocity) noexcept;
    void setHatDecay() noexcept;

    PatchBay bay;
    Settings settings;
    SmoothedKnobs<numKnobs> knobs; // what tick() plays from; the sliders here are gains
    double sampleRate = 96000.0;

    std::array<Core, numCores> cores;
    std::array<double, numCores> settledFor {}; // the clock each sample-and-hold was worked out for
    std::array<CutTail, numChannels> tails;
    ClosingFilter bassFilter, tomFilter;
    float hatCharge = 0.0f, hatKeep = 0.999f;
    int hatHitLeft = 0, hatHitSamples = 0;
    bool hatOpen = false;
    int tuneKnob = midTomTune; // of the tom or conga sounding

    std::array<float, numVoices> pending {};
    std::array<float, numChannels> channelNow {}, jackNow {};
    std::array<EdgeDetector, numVoices> triggers;
    float jackSmoothing = 1.0f, outputNow = 0.0f;
    DcBlocker centre;
};
} // namespace omega::lmdrum
