#pragma once

#include "Audio/LmDrumParams.h"
#include "Audio/LmDrumRecordings.h"
#include "Sequencer/LmDrumPatterns.h"

#include <Audio/DcBlocker.h>
#include <Audio/LadderFilter.h>
#include <Audio/SmoothedKnobs.h>
#include <Audio/Smoother.h>
#include <Audio/SteppedSample.h>
#include <Audio/StereoSample.h>
#include <Audio/TransientShaper.h>
#include <Modulation/EdgeDetector.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/DrumPlayer.h>

#include <array>

namespace omega::lmdrum
{
struct Settings
{
    std::array<float, numKnobs> knobs {};
    bool run = true, hostSync = true;
    bool recording = false; // drums played by hand go into the pattern
    bool click = false;     // the metronome, while the sequencer runs
    std::uint32_t muted = 0, soloed = 0, sent = 0; // bit c = mixer channel c; sent: through the wave designer and filter
    bool filterOn = false, highPass = false;
    int chosen = bass;      // the voice the panel is working on, which TRIGGER plays
    bool trigger = false;   // held: plays the repeats, or the chosen voice once when neither is set
    int stepRepeat = 0, noteRepeat = 0; // so many steps round and round; so many hits a step
};

// The jacks: a trigger input for each voice, the original's two tuning inputs and its sync, Behringer's filter input, and an
// output for each mixer channel.
enum Input { inTrigger1 = 0, inSnareCv = numVoices, inTomCv, inFilterCv, inSync, numInputs };
enum Output { outChannel1 = 0, outMixLeft = numChannels, outMixRight, outClock, numOutputs };

// A digital drum machine of 1982, built as its circuit is (docs/lmdrum/design.md): recordings in memory chips, stepped
// through by counters into 8-bit companding converters, then what little analogue circuitry each drum has. Ten drums can
// sound at once: snare and sidestick share one counter, the toms and congas another, the two hi-hats a third.
// The family's shared drum sequencer plays it.
// No JUCE here: the processor feeds it settings and MIDI and calls tick() once per sample at twice the host rate. The
// patch bay is in volts: audio +/-5 V, as at the original's converters, gates 0 to 5 V.
class LmDrumEngine
{
public:
    LmDrumEngine();
    static PatchBay makePatchBay();

    void prepare (double engineSampleRate);
    void setSettings (const Settings&);
    void setHostTransport (double ppq, double bpm, bool playing) noexcept { player.setHostTransport (ppq, bpm, playing); }
    PatchBay& patchBay() noexcept { return bay; }
    DrumSequencer& sequencer() noexcept { return player.patterns(); }
    const DrumSequencer& sequencer() const noexcept { return player.patterns(); }
    TransportClock& transport() noexcept { return player.transport(); }
    void midiStart() noexcept { player.midiStart(); }

    void hit (int voice, float velocity01) noexcept;  // at the next tick
    void play (int voice, float velocity01) noexcept; // by hand: a hit, and into the pattern when recording
    void noteOn (int midiNote, float velocity01) noexcept;
    void fill() noexcept { fillWanted = true; }       // AUTOFILL: from the next step to the end of the bar

    StereoSample tick() noexcept;

    // The note numbers of Behringer's version, and their General MIDI neighbours; -1 for a note that is none of ours.
    static int voiceOfNote (int midiNote) noexcept;

    int playingStep() const noexcept { return player.playingStep(); }
    bool isFilling() const noexcept { return fillWanted || fillSteps > 0; }
    float sentLevel() const noexcept { return sentPeak; } // of what goes to the wave designer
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
    void playStep() noexcept;
    void playRepeats() noexcept;
    StereoSample shapeAndFilter (StereoSample) noexcept;
    bool isSilenced (int channel) const noexcept
    {
        return (settings.muted >> channel & 1u) != 0 || (settings.soloed != 0 && (settings.soloed >> channel & 1u) == 0);
    }
    void setHatDecay() noexcept;

    PatchBay bay;
    Settings settings;
    SmoothedKnobs<numKnobs> knobs; // what tick() plays from; the sliders here are the left side's gains, the pans the right's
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
    float jackSmoothing = 1.0f;
    struct MixAmplifier { float now = 0.0f; DcBlocker centre; };
    std::array<MixAmplifier, 2> mixAmplifiers; // left and right

    // The wave designer and the filter, for the channels sent there.
    std::array<Smoother, numChannels> sends;
    TransientShaper shaper;
    std::array<LadderFilter, 2> filters;
    Smoother filterIn, filterHigh;
    float sentPeak = 0.0f, sentFall = 0.999f;

    // Autofill, and TRIGGER's repeats.
    bool fillWanted = false, crashNext = false, triggerWas = false;
    int fillSteps = 0, fillLength = 0;
    std::uint32_t dice = 0x2f6b51u;
    int repeatStep = -1, repeatPart = -1, repeatIn = 0;

    DrumPlayer player;
    int clickLeft = 0, clickSamples = 96; // of the metronome's pulse
};
} // namespace omega::lmdrum
