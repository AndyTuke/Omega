#pragma once

#include "Audio/Bq10Params.h"

#include <Modulation/EdgeDetector.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/StepClock.h>

#include <array>
#include <cstdint>

namespace omega::bq10
{
using omega::StepClock;

// The panel, read from the host's parameters once per block.
struct Settings
{
    std::array<float, numKnobs> knobs {};
    std::array<int, numRows> ranges { volts2, volts2, volts5 };
    int mode = continuous, source = StepClock::fromSong, divider = StepClock::perStep;
    bool triggersAreTen = true;
    std::array<bool, 2> reversed {};
    bool hasHost = true; // the song is there to follow
};

enum Input { inStep, inStartStop, inSpeed, inSpeedUp, inSpeedDown, inSync, inReset, inProcessor1, inProcessor2, inLog, inAntilog, inAdd1, inAdd2, numInputs };
enum Output { outSync, outA, outB, outC, outTriggers, outStep1, outStep8 = outStep1 + 7, outProcessor1, outProcessor2, outLog, outAntilog, outSum,
              outMinusFive, numOutputs }; // the last has no socket: it is what the adding amp's second channel hears without a cable

// A sequencer of control voltages, wired as the original: three rows of eight knobs, eight ways of going through them, a
// trigger for every step, and four small amplifiers beside it. It makes no sound: it plays what its sockets reach, and
// sends the first two rows out as notes. No JUCE here. The sockets carry volts.
class Bq10Engine
{
public:
    Bq10Engine();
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

    void pressStep() noexcept { stepPressed = true; }
    void holdStep (bool held) noexcept { stepHeld = held; }
    void pressStart() noexcept; // before setHostTransport, so that it joins the song in this block

    void tick() noexcept;

    // START, and whether the song lets it run now.
    bool isSwitchedOn() const noexcept { return switchedOn; }
    void setRunning (bool on, bool transport) noexcept;
    void rejoinHost() noexcept { clock.rejoin(); }

    // For the panel, the notes and the tests. A row's note is -1 while it is silent; its strike goes up at each new one.
    int column() const noexcept { return place.column; }
    bool rowIsOn (int row) const noexcept { return row == 2 || rowsApart() || place.row == row; }
    bool isRunning() const noexcept { return going; }
    bool clockIsHigh() const noexcept { return clockHigh; }
    int note (int row) const noexcept { return notes[(size_t) row]; }
    unsigned strike (int row) const noexcept { return strikes[(size_t) row]; }

private:
    struct Place { int row = 0, column = 0, columnC = 0; };
    bool rowsApart() const noexcept { return settings.mode == threeChannel; }
    bool waitsForStep() const noexcept { return settings.mode == loopReverseStepped || settings.mode == stepped; }
    int length() const noexcept { return rowsApart() ? numColumns : 2 * numColumns; }
    Place placeOf (std::int64_t step) const noexcept;
    int loopLength() const noexcept; // shorter with a cable from a step's trigger to RESET
    void toFirst() noexcept { steps = 0; fresh = true; place = placeOf (0); }
    void advance() noexcept;
    float knobVolts (int row, int column) const noexcept;

    PatchBay bay;
    Settings settings;
    double sampleRate = 96000.0;
    StepClock clock;
    EdgeDetector stepEdge, startStopEdge, resetEdge;

    std::int64_t steps = 0; // since the first
    Place place;
    bool fresh = true;      // the next step is the first, instead of the one after
    bool joining = false;    // the clock has been told already to take its place in the song
    bool switchedOn = false, transportPlays = true, going = false, clockHigh = false, stepPressed = false, stepHeld = false;
    int settle = 0;         // samples until the step's note is sent
    std::array<float, 2> glided {};

    std::array<int, 2> notes { -1, -1 };
    std::array<unsigned, 2> strikes {};
};
} // namespace omega::bq10
