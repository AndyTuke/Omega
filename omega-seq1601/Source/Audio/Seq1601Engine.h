#pragma once

#include "Audio/Seq1601Params.h"

#include <Modulation/EdgeDetector.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/TransportClock.h>

#include <array>
#include <cstdint>

namespace omega::seq1601
{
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

    void setHostTransport (double ppq, double bpm, bool playing) noexcept;
    void midiClockPulse() noexcept { clock.midiClockPulse(); }
    void midiStart() noexcept { clock.midiStart(); toFirst(); }
    void midiContinue() noexcept { clock.midiContinue(); }
    void midiStop() noexcept { clock.midiStop(); }
    bool isMidiClockActive() const noexcept { return clock.isMidiClockActive(); }
    void setPedal (bool down) noexcept { pedal = down; }

    void pressStep() noexcept { stepPressed = true; }
    void holdStep (bool held) noexcept { stepHeld = held; }
    void pressReset() noexcept { goToFirst(); }
    void pressStart() noexcept { if (! settings.startIsGate) switchedOn = ! switchedOn; }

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
    unsigned strike (int row) const noexcept { return strikes[(size_t) row]; }

private:
    int length() const noexcept { return settings.rows == twoEights ? rowLength : numSteps; }
    bool isOnBusThree (int row, int place) const noexcept { return settings.gates[(size_t) (row * rowLength + place)] == bus3; }
    int next (int row, int place) const noexcept;
    int randomPlace (int row) const noexcept;
    void place (std::int64_t lastPulse) noexcept;
    void advance() noexcept;
    void toFirst() noexcept { fresh = true; places = { next (0, -1), next (1, -1) }; }
    void goToFirst() noexcept;
    bool readClock() noexcept; // moves the phase on; true when a step begins
    bool gateStepIsHigh (int bus) const noexcept;

    PatchBay bay;
    Settings settings;
    double sampleRate = 96000.0;
    TransportClock clock;
    EdgeDetector clockEdge, syncEdge, stepEdge, resetEdge, startEdge, stopEdge, startStopEdge;

    std::array<int, 2> places { 0, 0 };
    std::int64_t pulses = 0; // steps since the start of the song, or since START
    bool fresh = true;       // the next step begins on the first place instead of after it
    bool switchedOn = false, transportPlays = true, going = false, clockHigh = false, stepPressed = false, stepHeld = false, pedal = false;

    double phase = 1.0, stepSamples = 12000.0, hostPpq = 0.0, hostBpm = 120.0;
    int sinceStep = 0, sincePulse = 1 << 30, pulseSamples = 0, pulseCount = 0;
    bool midiStepSeen = false;
    bool halfOwed = false; // two steps to a pulse: the second one is still to come

    std::array<int, 2> notes { -1, -1 };
    std::array<unsigned, 2> strikes {};
};
} // namespace omega::seq1601
