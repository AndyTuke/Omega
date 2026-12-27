#pragma once

#include "Audio/Pro1Params.h"
#include "Sequencer/NoteMemory.h"

#include <Audio/AdsrEnvelope.h>
#include <Audio/DcBlocker.h>
#include <Audio/Drift.h>
#include <Audio/Noise.h>
#include <Audio/RingingLadder.h>
#include <Audio/SmoothedKnobs.h>
#include <Audio/SwitchFade.h>
#include <Audio/SyncOscillator.h>
#include <Modulation/EdgeDetector.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/TransportClock.h>

#include <array>

namespace omega::pro1
{
// The panel, read from the host's parameters once per block.
struct Settings
{
    std::array<float, numKnobs> knobs {};
    std::array<bool, numSwitches> on {};
    std::array<int, numDestinations> sources {}; // a Bus for each
    int oscAOctave = 2, oscBOctave = 2, bank = bankOff, arpeggio = arpOff;
    bool hostSync = true;
    int hostPulsesPerQuarter = 4;
};

enum Input { inModWheel, inOscCv, inGateClock, inLfoCv, inExternal, inCutoff, inResonance, numInputs };
enum Output { outLfo, outKeyboard, outGate, outMixer, outFilterEnv, outAmpEnv, outPhones, outAudio, numOutputs };

// A one-voice synthesizer wired as the original: two oscillators (A can be forced to start over with B), a mixer with noise
// or an outside sound, a four-stage low-pass filter that whistles, two envelopes, and three sources of modulation that reach
// five places by the wheel or directly. An arpeggiator and a two-bank note sequencer step with the LFO, or with the song.
// No JUCE here: the processor feeds it settings and MIDI and calls tick() once per sample at twice the host rate. The
// sockets carry volts.
class Pro1Engine
{
public:
    Pro1Engine();
    static PatchBay makePatchBay();

    void prepare (double engineSampleRate);
    void setSettings (const Settings&);
    PatchBay& patchBay() noexcept { return bay; }
    const PatchBay& patchBay() const noexcept { return bay; }

    void noteOn (int midiNote, int velocity) noexcept;
    void noteOff (int midiNote) noexcept;
    void allNotesOff() noexcept;
    void setPitchBend (float to) noexcept { bendTarget = to; }        // -1 to +1
    void setModWheel (float to) noexcept { midiWheel = to; }          // 0 to 1
    void setHostTransport (double ppq, double bpm, bool playing) noexcept { clock.setHostTransport (ppq, bpm, playing); }
    void midiClockPulse() noexcept { clock.midiClockPulse(); }
    void midiStart() noexcept { clock.midiStart(); restart(); }
    void midiContinue() noexcept { clock.midiContinue(); }
    void midiStop() noexcept { clock.midiStop(); }

    float tick() noexcept;

    const NoteMemory& noteMemory() const noexcept { return memory; }
    void setNoteMemory (const NoteMemory&) noexcept;
    unsigned editCounter() const noexcept { return edits; }

    // The sequencer has no key of its own to start it: turning SEQUENCER to a bank does.
    bool isSwitchedOn() const noexcept { return running; }
    void setRunning (bool on, bool transport) noexcept;
    bool isMidiClockActive() const noexcept { return clock.isMidiClockActive(); }
    void rejoinHost() noexcept { clock.rejoin(); }

    // For the panel and the tests.
    bool gateIsOn() const noexcept { return gateNow; }
    double pitchOfA() const noexcept { return hertzA; }
    int playStep() const noexcept { return step; }

private:
    enum class Playing { keys, arpeggio, sequence };
    Playing playing() const noexcept;
    void restart() noexcept;
    void onClock() noexcept;
    void nextArpeggioNote() noexcept;
    void aimAt (int noteA, int noteB, bool glided) noexcept;
    void aimAtKeys (bool glided) noexcept;
    bool isRecording() const noexcept { return settings.on[record] && settings.bank != bankOff; }
    int bankIndex() const noexcept { return settings.bank == bank2 ? 1 : 0; }

    PatchBay bay;
    Settings settings;
    SmoothedKnobs<numKnobs> smoothedKnobs;
    double sampleRate = 96000.0;
    bool firstSettings = true;

    SyncOscillator oscA, oscB;
    Drift driftA, driftB;
    WhiteNoise noise;
    RingingLadder filter;
    DcBlocker beforeAmp;
    AdsrEnvelope filterEnv, ampEnv;
    TransportClock clock;
    EdgeDetector clockEdge;
    std::array<SwitchFade, numSwitches> switches;
    std::array<std::array<SwitchFade, 2>, numDestinations> busses; // the wheel's, the direct one

    NoteMemory memory = startingNotes();
    unsigned edits = 0;
    bool recordingBegun = false; // so the next note clears the bank

    HeldKeys keys, latched;
    Playing before = Playing::keys;
    bool running = false, transportPlays = true, stepGate = false, retriggerNow = false, gateNow = false, goingUp = true;
    int step = -1, transpose = 0, arpNote = -1, arpDirection = arpUp;
    double lfoPhase = 0.0, hertzA = 0.0, resetOfB = -1.0;
    float lfoSmoothed = 0.0f, lfoShare = 0.1f, midiWheel = 0.0f, wheel = 0.0f, bendTarget = 0.0f, bend = 0.0f, slowShare = 0.01f, follower = 0.0f;
    std::array<float, 2> pitch {}, target {};
    float glideShare = 1.0f;
    bool glideNext = false;
    int controlCounter = 0;
};
} // namespace omega::pro1
