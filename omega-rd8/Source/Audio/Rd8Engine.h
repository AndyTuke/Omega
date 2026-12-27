#pragma once

#include "Audio/Rd8Params.h"
#include "Audio/Rd8Voices.h"
#include "Sequencer/Rd8Patterns.h"

#include <Audio/DcBlocker.h>
#include <Audio/Noise.h>
#include <Audio/SendSection.h>
#include <Audio/SmoothedKnobs.h>
#include <Audio/Smoother.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/DrumPerformance.h>
#include <Sequencer/DrumPlayer.h>

#include <array>

namespace omega::rd8
{
struct Settings
{
    std::array<float, numKnobs> knobs {};
    std::array<bool, numSwitches> switches {}; // a conga for a tom, claves for the rim shot, maracas for the clap
    bool run = true, hostSync = true;
    bool recording = false; // drums played by hand go into the pattern
    bool click = false;     // not on this machine
    std::uint32_t muted = 0, soloed = 0, sent = 0; // bit v = voice v; sent: through the wave designer and filter
    bool filterOn = false, highPass = false;
    int chosen = bassDrum;  // the strip the panel is working on, which TRIGGER plays
    bool trigger = false;   // held: plays the repeats, or the chosen drum once when neither is set
    int stepRepeat = 0, noteRepeat = 0;
    int fill = 0;           // which of the bank's four fills AUTO FILL plays
};

// An analogue drum machine: every voice is its circuit's arithmetic (docs/rd8/design.md), played by the family's shared drum
// sequencer, with a wave designer and a filter for the drums sent there. No JUCE here: the processor feeds it settings and
// MIDI and calls tick() once per sample at twice the host rate.
class Rd8Engine
{
public:
    Rd8Engine();

    void prepare (double engineSampleRate);
    void setSettings (const Settings&);
    void setHostTransport (double ppq, double bpm, bool playing) noexcept { player.setHostTransport (ppq, bpm, playing); }
    PatchBay& patchBay() noexcept { return bay; } // empty: the panel has no sockets
    DrumSequencer& sequencer() noexcept { return player.patterns(); }
    const DrumSequencer& sequencer() const noexcept { return player.patterns(); }
    TransportClock& transport() noexcept { return player.transport(); }
    void midiStart() noexcept { player.midiStart(); }

    // At the next tick. 1 is a plain hit, 2 one as hard as the ACCENT strip's LEVEL is set to.
    void hit (int voice, float strength) noexcept;
    void play (int voice, float strength) noexcept; // by hand: a hit, and into the pattern when recording
    void noteOn (int midiNote, float velocity01) noexcept;
    void fill() noexcept { autofill.want(); }       // from the next step to the end of the bar

    float tick() noexcept;

    static int voiceOfNote (int midiNote) noexcept; // -1 for a note that is none of ours
    static float strengthOf (float velocity01) noexcept;

    int playingStep() const noexcept { return player.playingStep(); }
    bool isFilling() const noexcept { return autofill.isActive(); }
    float sentLevel() const noexcept { return sendSection.level(); }
    float voiceValue (int voice) const noexcept { return voiceNow[(size_t) voice]; } // volts, before its LEVEL

private:
    void strike (int voice, float strength) noexcept;
    void playStep() noexcept;
    bool isSilenced (int voice) const noexcept
    {
        return (settings.muted >> voice & 1u) != 0 || (settings.soloed != 0 && (settings.soloed >> voice & 1u) == 0);
    }

    PatchBay bay { {}, {} };
    Settings settings;
    SmoothedKnobs<numKnobs> knobs; // what tick() plays from; the LEVELs here are gains
    double sampleRate = 96000.0;

    // Sound
    BassDrum bass;
    SnareDrum snareDrum;
    std::array<Tom, 3> toms;
    Rim rim;
    Hands hands;
    Cowbell bell;
    Cymbal crash;
    Hats hats;
    Metal metal;
    WhiteNoise noise;
    OnePole noiseTop;
    Filter darkNoise;
    float noiseVolts = 0.1f;
    std::array<float, numVoices> pending {}, voiceNow {};
    std::array<Smoother, numVoices> sends;
    std::array<Smoother, numSwitches> quiet; // of a strip while it changes instruments
    SendSection sendSection;
    DcBlocker centre;

    // Time
    DrumFill autofill;
    HeldRepeats repeats;
    StepExtras extras;
    bool accented = false; // the step now playing
    std::uint32_t dice = 0x80880808u;
    DrumPlayer player;
};
} // namespace omega::rd8
