#pragma once

#include "Audio/Mc202Params.h"
#include "Audio/Mc202Voice.h"
#include "Sequencer/Mc202Composer.h"
#include "Sequencer/Mc202Memory.h"
#include "Sequencer/Mc202Player.h"
#include "Sequencer/Mc202Recorder.h"

#include <Audio/SmoothedKnobs.h>
#include <Modulation/EdgeDetector.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/HeldKeys.h>
#include <Sequencer/TransportClock.h>

#include <array>
#include <utility>

namespace omega::mc202
{
// The panel, read from the host's parameters once per block.
struct Settings
{
    Settings() noexcept
    {
        for (size_t i = 0; i < knobs.size(); ++i)
            knobs[i] = knobSpecs[i].defaultValue;
        for (size_t i = 0; i < choices.size(); ++i)
            choices[i] = choiceSpecs[i].initially;
    }
    std::array<float, numKnobs> knobs {};
    std::array<int, numChoices> choices {};
    bool hostSync = true;
};

enum Input { inSync, inKeyboardCv, inKeyboardGate, numInputs };
enum Output { outSync1, outSync2, outSynthCv, outSynthGate, outExtCv, outExtGate, outPhones, outAudio, numOutputs };

// The MicroComposer and its voice. The channel shown plays the voice, the other goes out as volts and as notes; a key held
// down takes the voice over. No JUCE: the processor feeds it settings, keys and MIDI and calls tick() once per sample at
// twice the host rate.
class Mc202Engine
{
public:
    Mc202Engine() : bay (makePatchBay()) {}
    static PatchBay makePatchBay();

    void prepare (double engineSampleRate);
    void setSettings (const Settings&) noexcept;
    PatchBay& patchBay() noexcept { return bay; }

    void pressKey (Key, bool shifted) noexcept;
    void releaseKey (Key) noexcept;
    void noteOn (int midiNote) noexcept;
    void noteOff (int midiNote) noexcept;
    void allNotesOff() noexcept;
    void setPitchBend (float to) noexcept { bendTarget = to; } // -1 to +1
    void setHostTransport (double ppq, double bpm, bool playing) noexcept { hostBpm = bpm; clock.setHostTransport (ppq, bpm, playing); }
    void midiClockPulse() noexcept { clock.midiClockPulse(); }
    void midiStart() noexcept { clock.midiStart(); player.rewind(); }
    void midiContinue() noexcept { clock.midiContinue(); }
    void midiStop() noexcept { clock.midiStop(); player.closeGates(); }

    float tick() noexcept;

    const Memory& memory() const noexcept { return notes; }
    void setMemory (const Memory&) noexcept;
    unsigned editCounter() const noexcept { return edits; }

    bool isSwitchedOn() const noexcept { return running; }
    void setRunning (bool on, bool transport) noexcept;
    bool isMidiClockActive() const noexcept { return clock.isMidiClockActive(); }
    void rejoinHost() noexcept { clock.rejoin(); }

    // The other channel's note, for the host: -1 while there is none.
    int otherNote() const noexcept { return otherSounds; }
    bool otherIsAccented() const noexcept { return otherAccented; }

    // For the panel and the tests.
    Display5 display() const noexcept { return composer.display (notes, player, recorder, isPlaying(), (int) (tempoNow + 0.5)); }
    bool startLampIsLit() const noexcept { return recorder.isRunning() ? ! recorder.isCountingIn() : isPlaying(); }
    bool lfoIsUp() const noexcept { return voice.lfoIsUp(); }
    int playingNote() const noexcept { return player.channel (composer.channel()).now; } // of the channel shown; -1 before the first
    bool isPlaying() const noexcept { return running && transportPlays && ! player.hasFinished(); }
    bool isRecording() const noexcept { return recorder.isRunning(); }
    bool gateIsOn() const noexcept { return note.gate; }
    double pitchHz() const noexcept { return voice.pitchHz(); }
    const Mc202Composer& keys() const noexcept { return composer; }

private:
    void playTick() noexcept;
    void startPlaying() noexcept;
    void stopPlaying() noexcept;
    void stopRecording() noexcept;
    void recordTick() noexcept;
    void readKeyboardSockets() noexcept;
    float nextMetronome() noexcept;

    PatchBay bay;
    Settings settings;
    SmoothedKnobs<numKnobs> smoothedKnobs;
    double sampleRate = 96000.0;

    Memory notes = startingMemory();
    Mc202Player player;
    Mc202Recorder recorder;
    Mc202Composer composer;
    unsigned edits = 0;

    Mc202Voice voice;
    Mc202Voice::Note note;
    HeldKeys held;
    std::array<int, numKeys> soundOf {}; // what each key down sounds, one more than its pitch
    int tapped = -1;

    TransportClock clock;
    EdgeDetector clockEdge;
    bool running = false, transportPlays = true;
    double hostBpm = 120.0, tempoNow = 120.0, recordPhase = 0.0;

    float volts = 2.0f, aim = 2.0f, otherVolts = 2.0f, otherAim = 2.0f, slideShare = 1.0f, bend = 0.0f, bendTarget = 0.0f, slowShare = 0.01f;
    bool sliding = false, otherSliding = false, otherAccented = false;
    int otherSounds = -1, controlCounter = 0;

    EdgeDetector keyboardGate;
    int keyboardNote = -1, settling = 0;

    double beepPhase = 0.0, beepStep = 0.0;
    float beepLevel = 0.0f, beepAim = 0.0f, beepFall = 0.999f;
};
} // namespace omega::mc202
