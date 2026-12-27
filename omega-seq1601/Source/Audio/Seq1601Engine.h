#pragma once

#include "Audio/Seq1601Params.h"

#include <Modulation/EdgeDetector.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/StepClock.h>

#include <array>
#include <cstdint>

namespace omega::seq1601
{
using omega::StepClock;
using enum StepClock::Source;
using enum StepClock::Divider;

// The panel, read from the host's parameters once per block.
struct Settings
{
    std::array<float, numSliders> sliders {};
    std::array<int, numSteps> gates {}; // a GateBus for each step
    int rows = sixteen, busThree = busOff, source = fromSong, divider = perStep;
    bool random = false, startIsGate = false, startHeld = false;
    bool hasHost = true; // the song is there to follow
};

enum Input { inSync, inStep, inReset, inStart, inStop, inStartStop, inClockFm, inPwm, inA, inB, inCv, inMultiple, numInputs };
enum Output { outSync, outBus1, outBus2, outBus3, outPosition1, outClockedGate, outClock, outMidiSwitch, outQuantA, outQuantB, outSeqA, outSeqB,
              outMultiple1, outMultiple2, outMultiple3, numOutputs };

// A sequencer of control voltages, wired as the original: sixteen sliders in one row or in two of eight, three gate busses
// each step can be put on, a clock whose speed and width can be driven, and two quantizers. It makes no sound: it plays
// what its sockets reach, and sends each row's notes out. No JUCE here. The sockets carry volts, gates ten of them.
class Seq1601Engine
{
public:
    Seq1601Engine();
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
    void setPedal (bool down) noexcept { pedal = down; }

    void pressStep() noexcept { stepPressed = true; }
    void holdStep (bool held) noexcept { stepHeld = held; }
    void pressReset() noexcept { goToFirst(); }
    void pressStart() noexcept; // before setHostTransport, so that it joins the song in this block

    void tick() noexcept;

    // START, and whether the song lets it run now.
    bool isSwitchedOn() const noexcept { return switchedOn; }
    void setRunning (bool on, bool transport) noexcept;
    void rejoinHost() noexcept { clock.rejoin(); }

    // For the panel, the notes and the tests. A row's note is -1 while it is silent; its strike goes up at each new one.
    int position (int row) const noexcept { return places[(size_t) row]; }
    bool isRunning() const noexcept { return going; }
    bool clockIsHigh() const noexcept { return clockHigh; }
    int note (int row) const noexcept { return notes[(size_t) row]; }
    unsigned strike (int row) const noexcept { return strikeCount[(size_t) row]; }

private:
    int length() const noexcept { return settings.rows == twoEights ? rowLength : numSteps; }
    bool isOnBusThree (int row, int place) const noexcept { return settings.gates[(size_t) (row * rowLength + place)] == bus3; }
    int next (int row, int place) const noexcept;
    int randomPlace (int row) const noexcept;
    void place (std::int64_t lastPulse) noexcept;
    void advance() noexcept;
    void toFirst() noexcept { fresh = true; places = { next (0, -1), next (1, -1) }; }
    void goToFirst() noexcept;
    bool gateStepIsHigh (int bus) const noexcept;

    PatchBay bay;
    Settings settings;
    double sampleRate = 96000.0;
    StepClock clock;
    EdgeDetector stepEdge, resetEdge, startEdge, stopEdge, startStopEdge;

    std::array<int, 2> places { 0, 0 };
    std::int64_t pulses = 0; // steps since the start of the song, or since START
    bool fresh = true;       // the next step begins on the first place instead of after it
    bool joining = false;    // the clock has been told already to take its place in the song
    bool switchedOn = false, transportPlays = true, going = false, clockHigh = false, stepPressed = false, stepHeld = false, pedal = false;

    int settle = 0; // samples until the step's note is sent
    std::array<int, 2> notes { -1, -1 };
    std::array<unsigned, 2> strikeCount {};
};
} // namespace omega::seq1601
