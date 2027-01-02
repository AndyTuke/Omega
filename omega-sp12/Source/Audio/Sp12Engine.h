#pragma once

#include "Audio/Sp12Channel.h"
#include "Audio/Sp12Params.h"
#include "Audio/Sp12Sampler.h"
#include "Sequencer/Sp12Composer.h"
#include "Sequencer/Sp12Memory.h"
#include "Sequencer/Sp12Player.h"
#include "Sequencer/Sp12Recorder.h"

#include <Audio/ClickPulse.h>
#include <Audio/DcBlocker.h>
#include <Audio/SeparateOutputs.h>
#include <Audio/SmoothedKnobs.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/ActionQueue.h>
#include <Sequencer/BeatClock.h>

#include <array>
#include <atomic>
#include <span>
#include <string_view>
#include <utility>

namespace omega::sp12
{
// The panel, read from the host's parameters once per block.
struct Settings
{
    Settings() noexcept
    {
        for (std::size_t i = 0; i < knobs.size(); ++i)
            knobs[i] = knobSpecs[i].defaultValue;
    }
    std::array<float, numKnobs> knobs {};
    bool hostSync = true;
    bool isLoaded = false; // all at once, from a project: no slider has been moved
};

// A sampling drum machine of 1985, built as its circuit is: eight channels that step through recordings of 12 bits at 26 kHz,
// a filter behind each that is not the same for any two pairs, a level that moves 833 times a second. Its own sequencer plays
// it, its front panel writes that, and it takes in sounds of its player's. No JUCE: the processor feeds it settings, keys, MIDI
// and recordings, and calls tick() once per sample at twice the host rate.
class Sp12Engine
{
public:
    Sp12Engine();
    static PatchBay makePatchBay() { return PatchBay ({ { "mix", "MIX OUT", JackKind::audio } }, {}); }

    void prepare (double engineSampleRate);
    void setSettings (const Settings&) noexcept;
    void setHasInput (bool yes) noexcept { hasInput = yes; }
    SeparateOutputs& separateSounds() noexcept { return apart; }
    PatchBay& patchBay() noexcept { return bay; }

    // together: a play key with TAP/REPEAT, RUN/STOP with RECORD. velocity: how hard, for dynamic buttons.
    void pressKey (Key, bool together, float velocity = 1.0f) noexcept;
    void releaseKey (Key) noexcept;
    void noteOn (int midiNote, float velocity01) noexcept;
    void noteOff (int) noexcept {}
    void allNotesOff() noexcept;
    bool hears (int midiChannel) const noexcept { return kit.omni != 0 || midiChannel == kit.midiChannel + 1; }
    static int soundOfNote (int midiNote) noexcept; // -1 for a note that is none of ours

    void setHostTransport (double ppq, double bpm, bool playing) noexcept { hostBpm = bpm; clock.source().setHostTransport (ppq, bpm, playing); }
    void midiClockPulse() noexcept { clock.source().midi().midiClockPulse(); }
    void midiStart() noexcept { clock.source().midi().midiStart(); restart(); }
    void midiContinue() noexcept { clock.source().midi().midiContinue(); clock.setContinuing(); }
    void midiStop() noexcept { clock.source().midi().midiStop(); }

    void takeInput (float v) noexcept;
    float tick() noexcept;

    // ---- What is kept: the segments and songs, and the kit
    const Memory& memory() const noexcept { return notes; }
    void setMemory (const Memory&) noexcept;
    unsigned editCounter() const noexcept { return edits; }
    const Kit& currentKit() const noexcept { return kit; }
    void setKit (const Kit&) noexcept;
    unsigned kitCounter() const noexcept { return kitEdits; }

    // ---- The recordings. What was there before is not touched again once this returns.
    void forgetCut (int place) noexcept { kit.cuts[(std::size_t) place] = {}; trimmed[(std::size_t) place] = false; ++kitEdits; }
    void setSound (int place, std::span<const std::int16_t>, bool isOwn) noexcept;
    bool takeOrder (Order& o) noexcept { return orders.pop (o); } // the message thread's
    Sp12Sampler& sampler() noexcept { return input; }
    int sampledInto() const noexcept { return sampleSound.load (std::memory_order_relaxed); }

    // ---- Running
    bool isSwitchedOn() const noexcept { return clock.source().isSwitchedOn(); }
    void setRunning (bool on, bool transport) noexcept;
    bool isMidiClockActive() const noexcept { return clock.source().midi().isMidiClockActive(); }
    void rejoinHost() noexcept { clock.source().rejoin(); }

    // ---- For the panel and the tests
    enum Lamp { setUpLamp, diskLamp, syncLamp, sampleLamp, songLamp, segmentLamp, tuneLamp, mixLamp, multiLamp, bankLamp, runLamp = bankLamp + numBanks, recordLamp, numLamps };
    std::uint32_t lamps() const noexcept;
    Lcd display() const noexcept;
    bool isPlaying() const noexcept { return clock.source().isRunning() && ! player.hasEnded(); }
    bool isRecording() const noexcept { return recording; }
    int tempoNow() const noexcept; // in tenths
    unsigned tempoByHand() const noexcept { return tempoKeys << 16 | (unsigned) segmentTempo; } // changes when the panel sets the segments' tempo
    const Sp12Player& song() const noexcept { return player; }
    float channelValue (int channel) const noexcept { return channels[(std::size_t) channel].value(); }
    bool isSounding (int channel) const noexcept { return channels[(std::size_t) channel].isSounding(); }

private:
    Desk desk() noexcept { return { notes, kit, player, library, isPlaying(), recording, hasInput, settings.hostSync, tempoNow() }; }
    void take (const Sp12Composer::Answer&) noexcept;
    void strike (int sound, float velocity01, int tune) noexcept;
    void playKey (int key, float velocity01) noexcept;
    void playHere (int sound, float velocity01, int tune) noexcept;
    void playTick() noexcept;
    void playHits (int segment, std::uint32_t now, bool straight) noexcept;
    void freeTick() noexcept;
    void roll (std::uint32_t tick) noexcept;
    void restart() noexcept;
    void pressRun (bool together) noexcept;
    void stop() noexcept;
    void measured() noexcept;
    void tapped() noexcept;
    void setTempo (int tenths) noexcept;
    void beep() noexcept { beepLeft = (int) (0.07 * sampleRate); }

    PatchBay bay;
    Settings settings;
    SmoothedKnobs<numKnobs> smoothedKnobs;
    double sampleRate = 96000.0;

    Memory notes;
    Kit kit;
    Library library;
    Sp12Player player;
    Sp12Recorder recorder;
    Sp12Composer composer;
    unsigned edits = 0, kitEdits = 0;
    ActionQueue<Order> orders;

    BeatClock clock;
    std::int64_t played = -1; // the last tick of the music
    double hostBpm = 120.0;
    int segmentTempo = 1000, tempoSeen = -1;
    unsigned tempoKeys = 0;
    bool recording = false, recordHeld = false, tapHeld = false, hasInput = true;

    // What keeps its own time while the music stands still: a roll, SEGMENT LENGTH counted out, RUN held in STEP PROGRAM.
    enum class Free { no, roll, measure, step };
    Free freely = Free::no;
    double freePart = 0.0;
    std::uint32_t freeTicks = 0;

    std::uint32_t erasing = 0, held = 0, rolling = 0; // sounds; keys; keys
    std::array<float, keysInBank> keyVelocity {};
    int sinceTap = 1 << 30, fullLeft = 0, blinkLeft = 0, beepLeft = 0;
    double beepPhase = 0.0;

    std::array<std::span<const std::int16_t>, numSounds> sounds {};
    std::array<bool, numSounds> trimmed {}; // its new recording is the part that was kept
    std::array<Sp12Channel, circuit::numChannels> channels;
    Sp12Sampler input;
    std::atomic<int> sampleSound { user1 };
    DcBlocker centre;
    SeparateOutputs apart;
    ClickPulse click;
};
} // namespace omega::sp12
