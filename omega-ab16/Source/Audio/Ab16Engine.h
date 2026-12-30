#pragma once

#include "Audio/Ab16Params.h"

#include <Modulation/PatchBay.h>
#include <Sequencer/HeldKeys.h>
#include <Sequencer/Quantizer.h>
#include <Sequencer/RowNotes.h>
#include <Sequencer/StepClock.h>

#include <array>
#include <cstdint>

namespace omega::ab16
{
using omega::StepClock;

// The panel, read from the host's parameters once per block. In the masks bit n is step n.
struct Settings
{
    std::array<float, numKnobs> knobs {};
    unsigned gates = 0xffff, active = 0xffff, slides = 0;
    std::array<int, numRows> ranges { volts2, volts2 }, behaviours { chroma, chroma }, transpose {}; // of each pair of sockets
    std::array<unsigned, numCustomScales> scales = ownScales;
    int mode = parallel, speeds = numSpeeds - 1;
    bool gateIsPositive = true, syncIsPositive = true;
    bool tempoFromSong = true;
    bool hasHost = true; // the song is there to follow
};

enum Input { inSync, numInputs };
enum Output { outCvA, outGateA, outCvB, outGateB, outSync, numOutputs };

// Two rows of eight knobs and eight ways through them. Side by side, each row has its own pair of sockets; in the other
// modes there is one line, which both pairs carry, each at its own range, scale and transposition. While it stands still it
// turns MIDI notes into volts. It makes no sound: it plays what its sockets reach, and sends its notes out. No JUCE here.
class Ab16Engine
{
public:
    Ab16Engine();
    static PatchBay makePatchBay();

    void prepare (double engineSampleRate);
    void setSettings (const Settings&);
    PatchBay& patchBay() noexcept { return bay; }
    const PatchBay& patchBay() const noexcept { return bay; }

    void setHostTransport (double ppq, double bpm, bool playing) noexcept { clock.setHostTransport (ppq, bpm, playing); }
    void midiClockPulse() noexcept { clock.midi().midiClockPulse(); }
    void midiStart() noexcept { clock.midi().midiStart(); toFirst(); }
    void midiContinue() noexcept { clock.midi().midiContinue(); }
    void midiStop() noexcept { clock.midi().midiStop(); }
    bool isMidiClockActive() const noexcept { return clock.midi().isMidiClockActive(); }
    void noteOn (int row, int midiNote) noexcept;
    void noteOff (int row, int midiNote) noexcept;
    void allNotesOff() noexcept { for (auto& k : keys) k.clear(); }

    // STEP JUMP: on to this step at once, and starting from it if it stands still. With the song stopped it sounds until
    // releaseStep.
    void jumpTo (int step) noexcept;
    void releaseStep() noexcept { stepHeld = false; }
    void pressStart() noexcept { setRunning (! clock.isSwitchedOn(), clock.mayPlay()); } // before setHostTransport, so that it joins the song in this block

    void tick() noexcept;

    // PLAY, and whether the song lets it run now.
    bool isSwitchedOn() const noexcept { return clock.isSwitchedOn(); }
    void setRunning (bool on, bool transport) noexcept;
    void rejoinHost() noexcept { clock.rejoin(); }

    // For the panel, the notes and the tests. A row's note is -1 while it is silent; its strike goes up at each new one.
    unsigned litSteps() const noexcept; // the steps whose knobs are in use now
    bool rowsApart() const noexcept { return settings.mode == turn || settings.mode == parallel; }
    bool isRunning() const noexcept { return clock.isRunning(); }
    int note (int row) const noexcept { return notes.note (row); }
    unsigned strike (int row) const noexcept { return notes.strike (row); }

private:
    // Where a line is: its place in the line, and whether it is on its way back.
    struct Place
    {
        int at = 0;
        bool back = false;
        bool operator== (const Place&) const = default;
    };
    static constexpr Place before { -1, false };

    int lines() const noexcept { return rowsApart() ? 2 : 1; }
    int length() const noexcept { return settings.mode == alternate || settings.mode == order || settings.mode == randomly ? stepCount : numColumns; }
    bool isRandom() const noexcept { return settings.mode == dutyRandom || settings.mode == randomly; }
    bool isGateRow() const noexcept { return settings.mode == cvDuty || settings.mode == dutyRandom; } // row B sets how long the notes are
    int stepOf (int line, int at) const noexcept;
    int stepNow (int line) const noexcept { return stepOf (line, places[(size_t) line].at); }
    bool isActive (int line, int at) const noexcept { return ((settings.active >> stepOf (line, at)) & 1u) != 0; }
    bool plays (int line) const noexcept { return isActive (line, places[(size_t) line].at) && ((settings.gates >> stepNow (line)) & 1u) != 0; }
    Place next (int line, Place from) const noexcept;
    Place anyPlace (int line) const noexcept;
    void placeAt (std::int64_t lastPulse) noexcept;
    void advance() noexcept;
    void toFirst() noexcept;
    void beginStep (bool glides) noexcept;
    float voltsOf (int step, int socket) const noexcept;
    float dutyNow() const noexcept;

    PatchBay bay;
    Settings settings;
    std::array<omega::Quantizer, numRows> quantizers;
    double sampleRate = 96000.0;
    StepClock clock;

    std::array<Place, 2> places {};
    std::int64_t pulses = 0; // steps since the start of the song, or since PLAY
    bool fresh = true;       // the next step is the first, instead of the one after
    bool jumped = false;     // the next step is the one jumped to
    bool stepHeld = false;
    int sinceStep = 0;       // samples
    double stepBegan = 0.0;  // how far through the clock's step the sounding one began: later, after a jump

    // What the two CV sockets carry: on the way from one voltage to the next, over a part of the step.
    struct Voltage { float from = 0.0f, to = 0.0f, now = 0.0f, glide = 0.0f; int step = 0; bool fromKeys = false; };
    std::array<Voltage, numRows> voltages {};
    std::array<HeldKeys, numRows> keys {};
    omega::RowNotes notes;
};
} // namespace omega::ab16
