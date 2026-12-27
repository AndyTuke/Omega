#include "Audio/Bq10Engine.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

namespace omega::bq10
{
namespace
{
constexpr float gateVolts = 10.0f, railVolts = 15.0f, threshold = 2.5f;
constexpr int lowestNote = 36; // 0 V as a note going out; a row at eight volts is in volts for hertz, where it is 1 V
constexpr int settling = 4;    // samples: a cable that sends a step back to the first does it before the step's note is sent
constexpr double slowestClock = 20.0, fastestClock = 500.0;

int noteOf (float volts, bool isHertz) noexcept
{
    const float octaves = isHertz ? std::log2 (std::max (volts, 1.0f)) : volts;
    return std::clamp (lowestNote + (int) std::lround (octaves * 12.0f), 0, 127);
}
float within (float volts, float limit) noexcept { return std::clamp (volts, -limit, limit); }
} // namespace

PatchBay Bq10Engine::makePatchBay()
{
    using K = JackKind;
    std::vector<JackDef> outputs { { "syncOut", "SYNC OUT", K::clock }, { "chA", "CH A", K::cv }, { "chB", "CH B", K::cv }, { "chC", "CH C", K::cv },
                                   { "multipleTrig", "MULTIPLE TRIG", K::gate } };
    for (int i = 1; i <= numColumns; ++i)
        outputs.push_back ({ "trig" + std::to_string (i), "TRIGGER " + std::to_string (i), K::gate });
    for (const auto& o : std::initializer_list<JackDef> { { "processor1Out", "TRIG PROCESSOR 1", K::gate }, { "processor2Out", "TRIG PROCESSOR 2", K::gate },
             { "logOut", "LOG AMP", K::cv }, { "antilogOut", "ANTILOG AMP", K::cv }, { "sumOut", "ADDING AMP", K::cv }, { "minusFive", "-5 V", K::cv, true } })
        outputs.push_back (o);
    PatchBay layout (std::move (outputs),
        { { "step", "STEP", K::gate }, { "startStop", "START/STOP", K::gate }, { "speed", "CLOCK LINEAR", K::cv }, { "speedUp", "CLOCK x2/VOLT", K::cv },
          { "speedDown", "CLOCK /2/VOLT", K::cv }, { "syncIn", "SYNC IN", K::clock }, { "reset", "RESET TRIG IN", K::gate },
          { "processor1In", "TRIG PROC 1 IN", K::gate }, { "processor2In", "TRIG PROC 2 IN", K::gate }, { "logIn", "LOG Hz/V IN", K::cv },
          { "antilogIn", "ANTILOG OCT/V IN", K::cv }, { "add1", "ADDING AMP CH 1", K::cv }, { "add2", "ADDING AMP CH 2", K::cv } });
    layout.setNormalSource (inAdd1, PatchBay::fiveVoltSource);
    layout.setNormalSource (inAdd2, PatchBay::sourceOfOutput (outMinusFive));
    return layout;
}

Bq10Engine::Bq10Engine() : bay (makePatchBay())
{
    for (size_t i = 0; i < settings.knobs.size(); ++i)
        settings.knobs[i] = knobSpecs[i].defaultValue;
}

void Bq10Engine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    clock.prepare (sampleRate);
    stepEdge.reset();
    startStopEdge.reset();
    resetEdge.reset();
    bay.clear();
    settle = 0;
    going = clockHigh = stepPressed = stepHeld = false;
    notes = { -1, -1 };
    toFirst();
    glided = { knobVolts (0, 0), knobVolts (1, 0) };
}

void Bq10Engine::setSettings (const Settings& s)
{
    const bool modeChanged = settings.mode != s.mode;
    settings = s;
    clock.setSource (s.source, s.divider, s.hasHost);
    if (modeChanged)
    {
        steps %= length();
        place = placeOf (steps);
        clock.rejoin();
    }
}

void Bq10Engine::pressStart() noexcept
{
    setRunning (! switchedOn, transportPlays);
}

void Bq10Engine::setRunning (bool on, bool transport) noexcept
{
    const bool started = transport && ! transportPlays, was = switchedOn && transportPlays;
    switchedOn = on;
    transportPlays = transport;
    if (! (switchedOn && transportPlays) || was)
        return;
    clock.relock(); // following the song, it joins on the song's step
    joining = true;
    if (started && ! clock.followsSong())
        toFirst();
}

// ---------------------------------------------------------------- Where the steps go

Bq10Engine::Place Bq10Engine::placeOf (std::int64_t step) const noexcept
{
    const int at = TimelineLock::wrap (step, 2 * numColumns), column = at % numColumns;
    Place p { 0, column, column };
    switch (settings.mode)
    {
        case loopReverseStepped:
        case continuousReverse: p.row = at / numColumns; p.column = p.row == 0 ? column : numColumns - 1 - column; break;
        case stepped:
        case continuous:
        case single:            p.row = at / numColumns; break;
        case alternate:         p.row = at % 2; p.column = at / 2; break;
        case randomly:
        {
            // Any of the sixteen, always the same one at the same place in the song.
            auto mixed = ((std::uint64_t) step + 1) * 0x9e3779b97f4a7c15ull;
            mixed = (mixed ^ (mixed >> 31)) * 0x94d049bb133111ebull;
            const int any = (int) ((mixed ^ (mixed >> 29)) & 15u);
            p.row = any / numColumns;
            p.column = any % numColumns;
            break;
        }
        default: break;
    }
    return p;
}

int Bq10Engine::loopLength() const noexcept
{
    if (settings.mode != randomly)
        for (int step = 1; step < length(); ++step)
            if (bay.isSource (inReset, PatchBay::sourceOfOutput (outStep1 + placeOf (step).column)))
                return step;
    return length();
}

void Bq10Engine::advance() noexcept
{
    if (! std::exchange (fresh, false))
        ++steps;
    if (settings.mode == single && steps >= length()) // through once, and it stops
    {
        toFirst();
        switchedOn = going = false;
        return;
    }
    place = placeOf (steps);
}

float Bq10Engine::knobVolts (int row, int column) const noexcept
{
    return settings.knobs[(size_t) (rowA + row * numColumns + column)] * rangeVolts[settings.ranges[(size_t) row]];
}

void Bq10Engine::tick() noexcept
{
    // ---- Starting and stopping
    if (startStopEdge.process (bay.read (inStartStop)))
        switchedOn = ! switchedOn;
    const bool was = going;
    going = switchedOn && transportPlays && ! clock.midi().isMidiStopped();
    if (going && ! was && ! std::exchange (joining, false) && clock.followsSong())
        clock.relock();

    // ---- Stepping
    double beats = settings.knobs[clockRate];
    if (bay.isCabled (inSpeed))
        beats = slowestClock + (fastestClock - slowestClock) * std::clamp (bay.read (inSpeed), 0.0f, 5.0f) / 5.0;
    beats *= std::exp2 ((double) within (bay.read (inSpeedUp), 5.0f) - (double) within (bay.read (inSpeedDown), 5.0f));
    const bool pulse = clock.next (bay.read (inSync), beats / 60.0 * StepClock::stepsPerBeat, going);
    std::int64_t lastPulse = 0;
    if (clock.takePlace (lastPulse) && settings.mode != single && ! waitsForStep())
    {
        steps = settings.mode == randomly ? lastPulse : TimelineLock::wrap (lastPulse, loopLength());
        place = placeOf (steps);
        fresh = false;
    }
    const bool byHand = stepEdge.process (bay.read (inStep)) || std::exchange (stepPressed, false);
    const bool stepNow = (pulse && going && ! waitsForStep()) || byHand;
    if (stepNow)
    {
        advance();
        settle = settling;
    }
    if (resetEdge.process (bay.read (inReset)))
    {
        toFirst();
        fresh = ! going; // while it runs the first step sounds at once, and the second comes with the clock
    }

    // ---- What comes out
    clockHigh = going && clock.phase() < (double) settings.knobs[duty];
    const bool held = stepHeld || stepEdge.isHigh();
    const bool high = waitsForStep() ? held : clockHigh || (held && ! going);
    const float trigger = settings.triggersAreTen ? gateVolts : 5.0f;
    bay.write (outTriggers, high ? trigger : 0.0f);
    for (int i = 0; i < numColumns; ++i)
        bay.write (outStep1 + i, high && place.column == i ? trigger : 0.0f);
    bay.write (outSync, going && clock.syncIsHigh (steps) ? gateVolts : 0.0f);

    // Socket A carries both rows when they take turns.
    const std::array<float, 2> volts { knobVolts (rowsApart() ? 0 : place.row, place.column), knobVolts (1, place.column) };
    for (size_t row = 0; row < 2; ++row)
    {
        const float knob = settings.knobs[row == 0 ? portamentoA : portamentoB];
        const float seconds = 0.5f * knob * knob;
        glided[row] += (volts[row] - glided[row]) * (seconds > 1.0e-5f ? (float) (1.0 - std::exp (-1.0 / (seconds * sampleRate))) : 1.0f);
        bay.write (outA + (int) row, glided[row]);
    }
    bay.write (outC, knobVolts (2, place.columnC));

    for (int i = 0; i < 2; ++i)
        bay.write (outProcessor1 + i, (bay.read (inProcessor1 + i) >= threshold) != settings.reversed[(size_t) i] ? railVolts : 0.0f);

    // Volts for hertz to volts for octaves, and back: WIDTH is the size of an octave, FREQUENCY where they start.
    const auto width = [this] (int knob) { return 0.8f + 0.4f * settings.knobs[(size_t) knob]; };
    const auto offset = [this] (int knob) { return (settings.knobs[(size_t) knob] - 0.5f) * 4.0f; };
    bay.write (outLog, within (std::log2 (std::max (bay.read (inLog), 0.01f)) * width (logWidth) + offset (logFrequency), gateVolts));
    bay.write (outAntilog, std::min (std::exp2 (std::min (bay.read (inAntilog), 8.0f) * width (antilogWidth) + offset (antilogFrequency)), gateVolts));
    bay.write (outMinusFive, -PatchBay::fiveVolts);
    bay.write (outSum, within (bay.read (inAdd1) * settings.knobs[addLevel1] + bay.read (inAdd2) * settings.knobs[addLevel2], gateVolts));

    // ---- The notes: rows A and B, each on its own or taking turns as A
    const bool strikeNow = settle > 0 && --settle == 0;
    for (size_t row = 0; row < 2 && settle == 0; ++row)
    {
        const bool sounds = high && (row == 0 || rowsApart());
        const int from = rowsApart() ? (int) row : place.row;
        const int now = sounds ? noteOf (volts[row], settings.ranges[(size_t) from] == hertzPerVolt) : -1;
        if (now >= 0 && (now != notes[row] || strikeNow))
            ++strikes[row];
        notes[row] = now;
    }
}
} // namespace omega::bq10
