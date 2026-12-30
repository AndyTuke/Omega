#include "Audio/Ab16Engine.h"

#include <Sequencer/Random.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace omega::ab16
{
namespace
{
constexpr float gateVolts = 10.0f, syncVolts = 5.0f, lowestHertzVolts = 0.5f;
constexpr double syncSeconds = 0.015;
constexpr float slideShare = 0.5f; // of the step, that a slide switched on by its key takes
constexpr std::uint32_t whichStep = 7;

float octavesOf (float volts, bool isHertz) noexcept { return isHertz ? std::log2 (std::max (volts, lowestHertzVolts)) : volts; }
float gateOf (bool high, bool positive) noexcept { return high == positive ? gateVolts : 0.0f; }
} // namespace

PatchBay Ab16Engine::makePatchBay()
{
    using K = JackKind;
    return PatchBay ({ { "cvA", "CV A OUT", K::cv }, { "gateA", "GATE A", K::gate }, { "cvB", "CV B OUT", K::cv }, { "gateB", "GATE B", K::gate }, { "syncOut", "SYNC OUT", K::clock } },
                     { { "syncIn", "SYNC IN", K::clock } });
}

Ab16Engine::Ab16Engine() : bay (makePatchBay())
{
    Settings s;
    for (size_t i = 0; i < s.knobs.size(); ++i)
        s.knobs[i] = knobSpecs[i].defaultValue;
    setSettings (s);
}

void Ab16Engine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    clock.prepare (sampleRate);
    bay.clear();
    notes.reset();
    allNotesOff();
    stepHeld = false;
    toFirst();
    for (int socket = 0; socket < numRows; ++socket)
    {
        const float volts = voltsOf (0, socket);
        voltages[(size_t) socket] = { volts, volts, volts };
    }
}

void Ab16Engine::setSettings (const Settings& s)
{
    const bool modeChanged = settings.mode != s.mode;
    settings = s;
    for (size_t i = 0; i < quantizers.size(); ++i)
    {
        const int b = s.behaviours[i];
        quantizers[i].setNotes (b < custom1 ? fixedScales[(size_t) b] : s.scales[(size_t) (b - custom1)]);
    }
    constexpr double stepsToABeat[numStepLengths] = { 1.0, 2.0, 4.0 };
    clock.setStepsPerBeat (stepsToABeat[s.speeds % numStepLengths]);
    clock.setSource (bay.isCabled (inSync) ? StepClock::fromTrigger : s.tempoFromSong ? StepClock::fromSong : StepClock::fromClock,
                     s.speeds < numStepLengths ? StepClock::perQuarter2 : StepClock::perStep, s.hasHost);
    if (modeChanged)
    {
        for (auto& p : places)
            p = { p.at % length(), false };
        clock.rejoin();
    }
    for (int socket = 0; socket < numRows; ++socket) // a turned knob is heard at once
        if (auto& v = voltages[(size_t) socket]; ! v.fromKeys)
            v.to = voltsOf (v.step, socket);
}

void Ab16Engine::setRunning (bool on, bool transport) noexcept
{
    if (clock.setRunning (on, transport))
        toFirst();
}

// ---------------------------------------------------------------- MIDI to volts

void Ab16Engine::noteOn (int row, int midiNote) noexcept
{
    if (clock.isRunning())
        return;
    keys[(size_t) row].press (midiNote);
}

void Ab16Engine::noteOff (int row, int midiNote) noexcept { keys[(size_t) row].release (midiNote); }

// ---------------------------------------------------------------- Where the steps go

int Ab16Engine::stepOf (int line, int at) const noexcept
{
    if (settings.mode == alternate)
        return (at % 2) * numColumns + at / 2;
    return line * numColumns + at;
}

// The active step after this one. All switched off: it stays where it is, and nothing sounds.
Ab16Engine::Place Ab16Engine::next (int line, Place from) const noexcept
{
    const int count = length();
    if (settings.mode != turn)
    {
        for (int i = 1; i <= count; ++i)
            if (const int to = (from.at + i) % count; isActive (line, to))
                return { to, false };
        return { std::max (from.at, 0), false };
    }
    const auto look = [&] (int at, int way)
    {
        for (at += way; at >= 0 && at < count; at += way)
            if (isActive (line, at))
                return at;
        return -1;
    };
    int way = from.back ? -1 : 1, to = look (from.at, way);
    if (to < 0)
        to = look (from.at, way = -way);
    if (to < 0)
        return { std::max (from.at, 0), false };
    return { to, look (to, way) < 0 ? way > 0 : way < 0 }; // it turns round at the last one, which plays once
}

// Any active step, always the same one at the same place in the song.
Ab16Engine::Place Ab16Engine::anyPlace (int line) const noexcept
{
    std::array<int, stepCount> open {};
    int count = 0;
    for (int i = 0; i < length(); ++i)
        if (isActive (line, i))
            open[(size_t) count++] = i;
    return { count > 0 ? open[(size_t) (luck (pulses, line, whichStep) * (float) count)] : 0, false };
}

// Put it where it would be had it run since the start of the song.
void Ab16Engine::placeAt (std::int64_t lastPulse) noexcept
{
    pulses = lastPulse;
    fresh = false;
    for (int line = 0; line < lines(); ++line)
    {
        std::array<Place, 2 * stepCount> round {};
        const Place first = next (line, before);
        size_t count = 0;
        for (Place p = first; count < round.size() && ! (count > 0 && p == first); p = next (line, p))
            round[count++] = p;
        places[(size_t) line] = isRandom() ? anyPlace (line) : round[(size_t) TimelineLock::wrap (lastPulse, (int) count)];
    }
}

void Ab16Engine::toFirst() noexcept
{
    fresh = true;
    jumped = false;
    for (int line = 0; line < 2; ++line)
        places[(size_t) line] = next (line, before);
}

void Ab16Engine::advance() noexcept
{
    ++pulses;
    if (std::exchange (jumped, false))
    {
        fresh = false;
        return beginStep (false);
    }
    const bool first = std::exchange (fresh, false);
    if (first)
        pulses = 0;
    if (! first)
        for (int socket = 0; socket < numRows; ++socket) // how the step being left leads into the next
        {
            const int left = stepNow (rowsApart() ? socket : 0);
            voltages[(size_t) socket].glide = settings.mode == cvSlide ? settings.knobs[(size_t) (numColumns + left)]
                                            : ((settings.slides >> left) & 1u) != 0 ? slideShare : 0.0f;
        }
    for (int line = 0; line < lines(); ++line)
        places[(size_t) line] = isRandom() ? anyPlace (line) : next (line, first ? before : places[(size_t) line]);
    beginStep (! first);
}

void Ab16Engine::jumpTo (int step) noexcept
{
    const int column = step % numColumns;
    if (settings.mode == alternate)
        places[0] = { 2 * column + step / numColumns, false };
    else
        places[0] = { length() == stepCount ? step : column, false };
    places[1] = { column, false };
    if (settings.mode == turn)
        for (auto& p : places)
            p.back = column == numColumns - 1;

    if (clock.isRunning())
        return beginStep (false);
    if (clock.mayPlay())
    {
        setRunning (true, true);
        jumped = true;
        return;
    }
    stepHeld = true;
    beginStep (false);
}

void Ab16Engine::beginStep (bool glides) noexcept
{
    for (auto& v : voltages)
    {
        v.from = v.now;
        if (! glides)
            v.glide = 0.0f;
    }
    sinceStep = 0;
    stepBegan = clock.phase() < 1.0 ? clock.phase() : 0.0;
    notes.stepped();
}

unsigned Ab16Engine::litSteps() const noexcept
{
    unsigned lit = 1u << stepNow (0);
    if (rowsApart())
        lit |= 1u << stepNow (1);
    else if (isGateRow() || settings.mode == cvSlide)
        lit |= lit << numColumns;
    return lit;
}

// ---------------------------------------------------------------- What comes out

float Ab16Engine::voltsOf (int step, int socket) const noexcept
{
    const auto s = (size_t) socket;
    const bool isHertz = settings.ranges[s] == hertzPerVolt;
    const float volts = settings.knobs[(size_t) step] * rangeVolts[settings.ranges[s]];
    if (settings.behaviours[s] == linear && settings.transpose[s] == 0)
        return volts;
    const float octaves = quantizers[s].process (octavesOf (volts, isHertz)) + (float) settings.transpose[s] / 12.0f;
    return isHertz ? std::exp2 (octaves) : octaves;
}

float Ab16Engine::dutyNow() const noexcept
{
    if (! isGateRow())
        return settings.knobs[duty];
    const auto& spec = knobSpecs[duty];
    return spec.min + (spec.max - spec.min) * settings.knobs[(size_t) (numColumns + stepNow (0))];
}

void Ab16Engine::tick() noexcept
{
    // ---- Stepping
    const bool going = clock.run();
    if (going)
        stepHeld = false;
    const float sync = bay.read (inSync);
    const bool pulse = clock.next (settings.syncIsPositive ? sync : syncVolts - sync, settings.knobs[speed] / 60.0 * clock.stepsPerBeat(), going);
    sinceStep = std::min (sinceStep + 1, 1 << 30);
    std::int64_t lastPulse = 0;
    if (clock.takePlace (lastPulse) && ! jumped)
    {
        placeAt (lastPulse);
        stepBegan = 0.0;
        for (auto& v : voltages)
            v.glide = 0.0f;
    }
    if (pulse && going)
        advance();

    // ---- The voltages: a step that is switched off leaves the last one standing
    const double through = clock.phase() - stepBegan;
    const bool high = stepHeld || (going && through < (double) dutyNow());
    std::array<int, numRows> sounding { -1, -1 };
    for (int socket = 0; socket < numRows; ++socket)
    {
        const int line = rowsApart() ? socket : 0;
        auto& v = voltages[(size_t) socket];
        auto& held = keys[(size_t) socket];
        if (going)
            held.clear();
        bool gate = false;
        if (held.size() > 0)
        {
            v.fromKeys = gate = true;
            const float octaves = (float) (held.last() - omega::noteAtZeroVolts) / 12.0f;
            v.to = settings.ranges[(size_t) socket] == hertzPerVolt ? std::min (std::exp2 (octaves), rangeVolts[hertzPerVolt]) : octaves;
            v.glide = 0.0f;
        }
        else if ((going || stepHeld) && plays (line))
        {
            gate = high;
            if (const int step = stepNow (line); std::exchange (v.step, step) != step || std::exchange (v.fromKeys, false))
                v.to = voltsOf (step, socket);
            if (gate && socket < lines())
                sounding[(size_t) socket] = omega::noteFromVolts (octavesOf (v.to, settings.ranges[(size_t) socket] == hertzPerVolt));
        }
        const double glides = 0.98 * (double) v.glide; // there a little before the next step
        v.now = glides > 0.0 && through < glides ? v.from + (v.to - v.from) * (float) std::max (through / glides, 0.0) : v.to;
        bay.write (socket == 0 ? outCvA : outCvB, v.now);
        bay.write (socket == 0 ? outGateA : outGateB, gateOf (gate, settings.gateIsPositive));
    }
    const bool syncNow = going && sinceStep < (int) (syncSeconds * sampleRate) && through < 0.5;
    bay.write (outSync, syncNow == settings.syncIsPositive ? syncVolts : 0.0f);
    notes.process (sounding);
}
} // namespace omega::ab16
