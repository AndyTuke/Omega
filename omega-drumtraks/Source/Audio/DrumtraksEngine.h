#pragma once

#include "Audio/DrumtraksCircuit.h"
#include "Audio/DrumtraksParams.h"
#include "Audio/DrumtraksRecordings.h"
#include "Sequencer/DrumtraksComposer.h"
#include "Sequencer/DrumtraksMemory.h"
#include "Sequencer/DrumtraksPlayer.h"
#include "Sequencer/DrumtraksRecorder.h"

#include <Audio/DcBlocker.h>
#include <Audio/LadderFilter.h>
#include <Audio/SmoothedKnobs.h>
#include <Audio/SteppedSample.h>
#include <Modulation/EdgeDetector.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/TransportClock.h>

#include <array>

namespace omega::drumtraks
{
// The panel, read from the host's parameters once per block.
struct Settings
{
    Settings() noexcept
    {
        for (size_t i = 0; i < knobs.size(); ++i)
            knobs[i] = knobSpecs[i].defaultValue;
    }
    std::array<float, numKnobs> knobs {};
    bool hostSync = true;
    int volumeOf (int drum) const noexcept { return (int) std::lround (knobs[(size_t) (firstVolume + drum)]); }
    int tuningOf (int drum) const noexcept { return (int) std::lround (knobs[(size_t) (firstTuning + drum)]); }
};

// A digital drum machine of 1983, built as its circuit is: recordings in memory chips, each stepped through by a counter at the
// speed of its tuning into an 8-bit companding converter, then what filter its channel has. Its own sequencer plays it, and
// its keys write that. No JUCE: the processor feeds it settings, keys and MIDI and calls tick() once per sample at twice
// the host rate.
class DrumtraksEngine
{
public:
    DrumtraksEngine();
    static PatchBay makePatchBay() { return PatchBay ({ { "mix", "AUDIO OUT", JackKind::audio } }, {}); }

    void prepare (double engineSampleRate);
    void setSettings (const Settings&) noexcept;
    PatchBay& patchBay() noexcept { return bay; }

    void pressKey (Key, bool together) noexcept; // a drum's key together with ACCENT, an arrow together with the other
    void releaseKey (Key) noexcept;
    void noteOn (int midiNote, float velocity01) noexcept;
    void noteOff (int midiNote) noexcept;
    void allNotesOff() noexcept { erasing = 0; accentHeld = false; }
    static int drumOfNote (int midiNote) noexcept; // -1 for a note that is none of ours

    void setHostTransport (double ppq, double bpm, bool playing) noexcept { hostBpm = bpm; clock.setHostTransport (ppq, bpm, playing); }
    void midiClockPulse() noexcept { clock.midiClockPulse(); }
    void midiStart() noexcept { clock.midiStart(); restart(); }
    void midiContinue() noexcept { clock.midiContinue(); }
    void midiStop() noexcept { clock.midiStop(); }

    float tick() noexcept;

    const Memory& memory() const noexcept { return notes; }
    void setMemory (const Memory&) noexcept;
    unsigned editCounter() const noexcept { return edits; }

    bool isSwitchedOn() const noexcept { return running; }
    void setRunning (bool on, bool transport) noexcept;
    bool isMidiClockActive() const noexcept { return clock.isMidiClockActive(); }
    void rejoinHost() noexcept { clock.rejoin(); }

    // For the panel and the tests.
    Display4 display() const noexcept;
    std::uint32_t lamps() const noexcept { return lampsOf (composer.function()); }
    bool isPlaying() const noexcept { return running && transportPlays && ! player.hasEnded(); }
    bool isRecording() const noexcept { return isPlaying() && isOfRecording (composer.function()); }
    bool isBlinking() const noexcept { return blinkLeft > 0; } // the panel, at the start of every pattern
    bool setsSongTempo() const noexcept { return composer.setsSongTempo(); }
    int tempoNow() const noexcept { return (int) std::lround (bpm()); }
    const DrumtraksPlayer& song() const noexcept { return player; }
    int chosenDrum() const noexcept { return chosen; } // whose volume and tuning the two knobs turn
    float channelValue (int channel) const noexcept { return channels[(size_t) channel].now; }

private:
    struct Channel
    {
        SteppedSample player;
        CutTail tail;
        int drum = 0;
        float level = 0.0f, now = 0.0f;
        double clock = 20000.0;
    };
    // The filter that closes behind the blow.
    struct ClosingFilter
    {
        LadderFilter filter;
        circuit::FilterControl control {};
        double charge = 5.0, follow = 0.001, empty = 0.01;
        int channel = 0;
        void prepare (double sampleRate, int ofChannel) noexcept;
        void hit (double tuningVolts, double sampleRate) noexcept;
        float process (float in, bool closing) noexcept;
    };
    // Two poles round an op-amp, in the state-variable form.
    struct FixedFilter
    {
        double g = 0.1, k = 1.0, a = 1.0, s1 = 0.0, s2 = 0.0;
        void prepare (double sampleRate, const circuit::TwoPole&) noexcept;
        float process (float in) noexcept;
    };
    struct Pole
    {
        float share = 1.0f, now = 0.0f;
        void prepare (double sampleRate, double seconds) noexcept { share = (float) (1.0 - std::exp (-1.0 / (seconds * sampleRate))); now = 0.0f; }
        float process (float in) noexcept { return now += share * (in - now); }
    };

    void strike (int drum, int units, int tuning) noexcept;
    void playHere (int drum, bool accented, int velocityVolume) noexcept;
    void playTick() noexcept;
    void restart() noexcept;
    void toggleRun() noexcept;
    void stop() noexcept;
    double bpm() const noexcept;
    int panelTempo() const noexcept { return nearestTempo ((double) settings.knobs[tempo]); }

    PatchBay bay;
    Settings settings;
    SmoothedKnobs<numKnobs> smoothedKnobs;
    double sampleRate = 96000.0;

    Memory notes;
    DrumtraksPlayer player;
    DrumtraksRecorder recorder;
    DrumtraksComposer composer;
    unsigned edits = 0;

    TransportClock clock;
    EdgeDetector clockEdge;
    bool running = false, transportPlays = true, accentHeld = false;
    double hostBpm = 120.0;
    std::uint32_t erasing = 0; // the drums whose keys are held in ERASE INSTRUMENT
    int chosen = bass, blinkLeft = 0, fullLeft = 0, settingShown = -1, settingLeft = 0;

    std::array<std::array<double, topSetting + 1>, numDrums> clocks {}, volts {};
    std::array<Channel, circuit::numChannels> channels;
    ClosingFilter bassFilter, tomFilter;
    FixedFilter snareFilter, hatFilter;
    Pole cymbalPole, percussionPole;
    DcBlocker centre;
    double hatCharge = 0.0, hatKeep = 0.999, hatEnd = 0.99;
    float hatLevel = 0.0f;
    int clickLeft = 0, clickSamples = 96;
    float clickLevel = 0.0f;
};

} // namespace omega::drumtraks
