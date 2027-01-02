#pragma once

#include "Audio/BmxCircuit.h"
#include "Audio/BmxRecordings.h"
#include "Sequencer/BmxPatterns.h"

#include <Audio/ClickPulse.h>
#include <Audio/DcBlocker.h>
#include <Audio/ResonantLowPass.h>
#include <Audio/SendSection.h>
#include <Audio/SeparateOutputs.h>
#include <Audio/SmoothedKnobs.h>
#include <Audio/Smoother.h>
#include <Audio/SteppedSample.h>
#include <Audio/StereoSample.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/DrumPerformance.h>
#include <Sequencer/DrumPlayer.h>

#include <array>

namespace omega::bmx
{
struct Settings
{
    std::array<float, numKnobs> knobs {};
    bool run = true, hostSync = true;
    bool recording = false; // pads played by hand go into the pattern
    bool click = false;     // the metronome, while the sequencer runs
    std::uint32_t muted = 0, soloed = 0, sent = 0; // bit c = card c; sent: through the wave designer and filter
    bool filterOn = false, highPass = false;
    int chosen = bass3;     // the pad the panel is working on, which TRIGGER plays
    bool trigger = false;   // held: plays the repeats, or the chosen pad once when neither is set
    int stepRepeat = 0, noteRepeat = 0; // so many steps round and round; so many hits a step
};

// A digital drum machine of 1981, built as its circuit is (docs/bmx/design.md): eight cards, each a memory chip, a counter
// with its own clock, an 8-bit companding converter that is the volume control too, and a steep filter. A card plays one
// sound at a time, so its three pads cut each other off. The family's shared drum sequencer plays it.
// No JUCE here: the processor feeds it settings and MIDI and calls tick() once per sample at twice the host rate.
class BmxEngine
{
public:
    BmxEngine();

    void prepare (double engineSampleRate);
    void setSettings (const Settings&);
    void rejoinHost() noexcept { player.rejoinHost(); }
    void setHostTransport (double ppq, double bpm, bool playing) noexcept { player.setHostTransport (ppq, bpm, playing); }
    SeparateOutputs& separateSounds() noexcept { return apart; }
    PatchBay& patchBay() noexcept { return bay; } // empty: the panel has no sockets
    DrumSequencer& sequencer() noexcept { return player.patterns(); }
    const DrumSequencer& sequencer() const noexcept { return player.patterns(); }
    TransportClock& transport() noexcept { return player.transport(); }
    void midiStart() noexcept { player.midiStart(); }

    void hit (int voice, float velocity01) noexcept;  // at the next tick
    void play (int voice, float velocity01) noexcept; // by hand: a hit, and into the pattern when recording
    void noteOn (int midiNote, float velocity01) noexcept;
    void fill() noexcept { autofill.want(); }         // AUTOFILL: from the next step to the end of the bar

    StereoSample tick() noexcept;

    // Every pad's own note, close to General MIDI, and GM's neighbours; -1 for a note that is none of ours.
    static int voiceOfNote (int midiNote) noexcept;

    int playingStep() const noexcept { return player.playingStep(); }
    bool isFilling() const noexcept { return autofill.isActive(); }
    float sentLevel() const noexcept { return sendSection.level(); } // of what goes to the wave designer
    float cardValue (int card) const noexcept { return cards[(size_t) card].out; } // before its fader

private:
    struct CardState
    {
        SteppedSample player;
        CutTail tail;
        std::array<ResonantLowPass, circuit::filterStages> filter;
        circuit::Divider divider {};
        double envelope = 0.0;     // volts
        double pitch = 1.0;        // the pad's own, on top of TUNE
        float velocity = 0.0f, converted = 0.0f, out = 0.0f;
        int held = circuit::never; // the step at which the envelope begins to fall
    };

    void strike (int voice, float velocity) noexcept;
    void playStep() noexcept;
    float cardSample (int card) noexcept;
    bool isSilenced (int card) const noexcept
    {
        return (settings.muted >> card & 1u) != 0 || (settings.soloed != 0 && (settings.soloed >> card & 1u) == 0);
    }

    PatchBay bay { {}, {} };
    Settings settings;
    SmoothedKnobs<numKnobs> knobs; // what tick() plays from; the faders here are the left side's gains, the pans the right's
    SeparateOutputs apart;
    double sampleRate = 96000.0;

    std::array<CardState, numCards> cards;
    std::array<double, numCards> fallPerSample {}; // of each envelope, from DECAY; 0 for none
    std::array<float, numVoices> pending {};
    std::array<Smoother, numCards> sends;
    SendSection sendSection;
    std::array<DcBlocker, 2> centres;

    DrumFill autofill;
    HeldRepeats repeats;
    std::uint32_t dice = 0x51c3a7u;
    DrumPlayer player;
    ClickPulse metronome;
};
} // namespace omega::bmx
