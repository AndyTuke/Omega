#pragma once

#include "Audio/DrumVoice.h"
#include "Audio/MicTrigger.h"
#include "Audio/Sds3Params.h"

#include <Audio/Oscillator.h>
#include <Audio/Smoother.h>
#include <Audio/SmoothedKnobs.h>
#include <Audio/SwitchFade.h>
#include <Modulation/PatchBay.h>

#include <array>

namespace omega::sds3
{
// The panel's switches, read from the host's parameters once per block.
struct Settings
{
    std::array<float, numKnobs> knobs {};
    struct DrumSwitches { bool mic = true, bendDown = true, lfo = false, run = false; };
    std::array<DrumSwitches, numDrums> drums {};
    bool lfoFast = false, lfoSine = true, lfoOn = true, runGlide = false;
};

// The jacks, each kind in channel order.
enum Input { inMic1, inMic2, inMic3, inMic4, inPitchPedal, numInputs };
enum Output { outMic1, outMic2, outMic3, outMic4, outChannel1, outChannel2, outChannel3, outChannel4, outMix, numOutputs };

// Four analogue drum channels, each an oscillator and noise with a decay, a pitch bend and an impact
// click, and one effects section (an LFO and a sample and hold) any of them can take its pitch from.
// No JUCE here: the processor feeds it settings and MIDI, and calls tick() once per sample at twice
// the host rate. The patch bay is in volts, as on the real jacks: audio +/-5 V, triggers 0 to 5 V.
class Sds3Engine
{
public:
    Sds3Engine();
    static PatchBay makePatchBay();

    void prepare (double engineSampleRate);
    void setSettings (const Settings&);
    PatchBay& patchBay() noexcept { return bay; }

    void hit (int drum, float velocity01) noexcept;            // at the next tick
    void noteOn (int midiNote, float velocity01) noexcept { hit (drumOfNote (midiNote), velocity01); }
    void setDecayKill (bool on) noexcept { decayKill = on; }   // the DECAY KILL footswitch: every drum stops short
    void choke() noexcept;                                     // ends what is sounding; the next hit plays as normal

    float tick() noexcept;

    // Every note plays something: C, C#, D, D# are channels 1 to 4, and so on up.
    static constexpr int drumOfNote (int midiNote) noexcept { return midiNote % numDrums; }

    // For the panel's lights and the tests.
    float drumLevel (int drum) const noexcept { return voices[(size_t) drum].level(); }
    float lfoValue() const noexcept { return lfoNow; }
    float runValue (int drum) const noexcept { return runs[(size_t) drum].get(); }

private:
    void startDrum (size_t drum, float velocity01) noexcept;
    void updateControlRate() noexcept;

    PatchBay bay;
    Settings settings;
    SmoothedKnobs<numKnobs> smoothedKnobs; // what tick() plays from
    double sampleRate = 96000.0;

    std::array<DrumVoice, numDrums> voices;
    std::array<MicTrigger, numDrums> mics;
    std::array<float, numDrums> pendingHits {};   // 0: none

    Oscillator lfo;
    SwitchFade lfoSquare;
    std::array<SwitchFade, numDrums> lfoSend, runSend;
    float lfoNow = 0.0f;

    // RUN: a sample of noise per hit, held; it moves to a new value at once or over RUN TIME.
    class HeldValue
    {
    public:
        void reset() noexcept { now = target = 0.0f; }
        void sample (float value) noexcept { target = value; }
        float next (float coefficient) noexcept { return now += coefficient * (target - now); }
        float get() const noexcept { return now; }

    private:
        float now = 0.0f, target = 0.0f;
    };
    std::array<HeldValue, numDrums> runs;
    WhiteNoise sampler;
    float runCoefficient = 1.0f;

    bool decayKill = false;
    int controlCounter = 0;
};
} // namespace omega::sds3
