#include "Audio/Seq1601Engine.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace omega::seq1601
{
namespace
{
constexpr float gateVolts = 10.0f, sliderVolts = 5.0f;
constexpr float quantizedShare = 0.4f; // a slider's five volts are two octaves
constexpr int notesPerOctave = 12, lowestNote = 36; // 0 V as a note going out
constexpr double stepsPerBeat = 4.0;

float quantized (float volts) noexcept
{
    return std::round (std::clamp (volts * quantizedShare, 0.0f, 2.0f) * (float) notesPerOctave) / (float) notesPerOctave;
}
int noteOf (float volts) noexcept { return std::clamp (lowestNote + (int) std::lround (volts * (float) notesPerOctave), 0, 127); }
} // namespace

PatchBay Seq1601Engine::makePatchBay()
{
    using K = JackKind;
    PatchBay layout (
        { { "syncOut", "SYNC OUT", K::clock }, { "gateBus1", "GATE BUS 1", K::gate }, { "gateBus2", "GATE BUS 2", K::gate }, { "gateBus3", "GATE BUS 3", K::gate },
          { "position1", "POSITION 1", K::gate }, { "clockedGate", "CLOCKED GATE 1", K::gate }, { "clockOut", "CLOCK OUT", K::clock },
          { "midiSwitch", "MIDI SWITCH", K::gate }, { "quantA", "QUANTIZED A", K::cv }, { "quantB", "QUANTIZED B", K::cv },
          { "seqA", "SEQUENCER A", K::cv }, { "seqB", "SEQUENCER B", K::cv }, { "multiple1", "MULTIPLE 1", K::cv },
          { "multiple2", "MULTIPLE 2", K::cv }, { "multiple3", "MULTIPLE 3", K::cv } },
        { { "syncIn", "SYNC IN", K::clock }, { "step", "STEP", K::gate }, { "reset", "RESET", K::gate }, { "start", "START", K::gate },
          { "stop", "STOP", K::gate }, { "startStop", "START/STOP", K::gate }, { "clockFm", "CLOCK FM", K::cv }, { "pwm", "PWM", K::cv },
          { "inputA", "INPUT A", K::cv }, { "inputB", "INPUT B", K::cv }, { "cvIn", "CV INPUT", K::cv }, { "multiple", "MULTIPLE IN", K::cv } });
    layout.setNormalSource (inClockFm, PatchBay::sourceOfOutput (outBus1));
    layout.setNormalSource (inA, PatchBay::sourceOfOutput (outSeqA));
    layout.setNormalSource (inB, PatchBay::sourceOfOutput (outSeqB));
    return layout;
}

Seq1601Engine::Seq1601Engine() : bay (makePatchBay())
{
    for (size_t i = 0; i < settings.sliders.size(); ++i)
        settings.sliders[i] = sliderSpecs[i].defaultValue;
    settings.gates.fill (bus1);
}

void Seq1601Engine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    clock.prepare (sampleRate);
    for (auto* e : { &clockEdge, &syncEdge, &stepEdge, &resetEdge, &startEdge, &stopEdge, &startStopEdge })
        e->reset();
    bay.clear();
    phase = 1.0;
    pulses = 0;
    sincePulse = 1 << 30;
    pulseSamples = pulseCount = sinceStep = 0;
    halfOwed = going = clockHigh = stepPressed = stepHeld = false;
    notes = { -1, -1 };
    toFirst();
}

void Seq1601Engine::setSettings (const Settings& s)
{
    const bool rowsChanged = settings.rows != s.rows, sourceChanged = settings.source != s.source || settings.divider != s.divider;
    if (settings.startIsGate && ! s.startIsGate)
        switchedOn = false; // letting go of a held START, in effect
    settings = s;
    clock.setHostSync (s.source == fromSong && s.hasHost, stepsPerBeat);
    if (rowsChanged)
    {
        for (auto& p : places)
            p %= length();
        clock.rejoin();
    }
    if (sourceChanged)
    {
        pulseCount = 0;
        halfOwed = false;
        clockEdge.reset();
        clock.relock();
    }
}

void Seq1601Engine::setHostTransport (double ppq, double bpm, bool playing) noexcept
{
    clock.setHostTransport (ppq, bpm, playing);
    hostPpq = ppq;
    hostBpm = std::max (bpm, 1.0);
}

void Seq1601Engine::setRunning (bool on, bool transport) noexcept
{
    const bool started = transport && ! transportPlays, was = switchedOn && transportPlays;
    switchedOn = on;
    transportPlays = transport;
    if (! (switchedOn && transportPlays) || was)
        return;
    clock.relock(); // following the song, it joins on the song's step
    if (started && ! (settings.source == fromSong && settings.hasHost))
        toFirst();
}

// ---------------------------------------------------------------- Where the steps go

// The step after this one: GATE BUS 3 makes a step be passed over, or sends the row back to its first.
int Seq1601Engine::next (int row, int from) const noexcept
{
    const int count = length();
    int to = (from + 1) % count;
    if (settings.busThree == busSkips)
    {
        for (int tries = 0; tries < count && isOnBusThree (row, to); ++tries)
            to = (to + 1) % count;
        if (isOnBusThree (row, to))
            return std::max (from, 0); // all are passed over
    }
    else if (settings.busThree == busResets && isOnBusThree (row, to))
        to = 0;
    return to;
}

// Any step but one passed over, always the same one at the same place in the song.
int Seq1601Engine::randomPlace (int row) const noexcept
{
    auto mixed = (std::uint64_t) pulses * 0x9e3779b97f4a7c15ull + (std::uint64_t) (row + 1) * 0xbf58476d1ce4e5b9ull;
    mixed ^= mixed >> 31;
    mixed *= 0x94d049bb133111ebull;
    mixed ^= mixed >> 29;
    std::array<int, numSteps> open {};
    int count = 0;
    for (int i = 0; i < length(); ++i)
        if (! (settings.busThree != busOff && isOnBusThree (row, i)))
            open[(size_t) count++] = i;
    return count > 0 ? open[(size_t) (mixed % (std::uint64_t) count)] : 0;
}

// Put it where it would be had it run since the start of the song.
void Seq1601Engine::place (std::int64_t lastPulse) noexcept
{
    pulses = lastPulse;
    fresh = false;
    for (int row = 0; row < 2; ++row)
    {
        if (settings.rows == sixteen && row == 1)
            break;
        std::array<int, numSteps> order {};
        int count = 0;
        const int first = next (row, -1);
        for (int p = first; count < length(); p = next (row, p))
        {
            if (count > 0 && p == first)
                break;
            order[(size_t) count++] = p;
        }
        places[(size_t) row] = settings.random ? randomPlace (row) : order[(size_t) TimelineLock::wrap (lastPulse, count)];
    }
}

void Seq1601Engine::advance() noexcept
{
    ++pulses;
    const bool first = std::exchange (fresh, false);
    if (first)
        pulses = 0;
    for (int row = 0; row < (settings.rows == twoEights ? 2 : 1); ++row)
        places[(size_t) row] = settings.random ? randomPlace (row) : next (row, first ? -1 : places[(size_t) row]);
}

void Seq1601Engine::goToFirst() noexcept
{
    toFirst();
    fresh = ! going; // while it runs the first step sounds at once, and the second comes with the clock
}

// ---------------------------------------------------------------- The clock

bool Seq1601Engine::readClock() noexcept
{
    const bool cabledSync = syncEdge.process (bay.read (inSync));
    const float song = clock.next();
    ++sinceStep;
    sincePulse = std::min (sincePulse + 1, 1 << 30);

    std::int64_t lastPulse = 0;
    if (clock.takeTimelineLock (lastPulse) && settings.source == fromSong)
    {
        place (lastPulse);
        clockEdge.reset();
        const double at = hostPpq * stepsPerBeat;
        phase = at - std::floor (at);
        stepSamples = sampleRate * 60.0 / hostBpm / stepsPerBeat;
    }

    const bool midi = clock.isMidiClockActive() && (settings.source == fromSong || settings.source == fromMidi);
    midiStepSeen = midiStepSeen && midi;
    const bool song16ths = midi || (settings.source == fromSong && settings.hasHost);
    if (song16ths)
    {
        if (! clockEdge.process (song))
        {
            phase = std::min (0.999, phase + 1.0 / stepSamples);
            return false;
        }
        if (! midi)
            stepSamples = sampleRate * 60.0 / hostBpm / stepsPerBeat;
        else if (std::exchange (midiStepSeen, true)) // the first has nothing before it to measure from
            stepSamples = std::max (32, sinceStep);
        return true;
    }

    if (settings.source == fromTrigger)
    {
        phase = std::min (0.999, phase + 1.0 / stepSamples);
        const bool twoSteps = settings.divider == perQuarter2;
        if (cabledSync)
        {
            pulseSamples = sincePulse < (int) (4.0 * sampleRate) ? sincePulse : 0;
            sincePulse = 0;
            halfOwed = twoSteps && pulseSamples > 0;
            const int perOne = settings.divider == perQuarter24 ? 6 : settings.divider == perQuarter48 ? 12 : 1;
            const bool begins = pulseCount == 0;
            pulseCount = (pulseCount + 1) % perOne;
            if (begins && sinceStep < (int) (4.0 * sampleRate))
                stepSamples = std::max (32.0, twoSteps && pulseSamples > 0 ? pulseSamples * 0.5 : (double) sinceStep);
            return begins;
        }
        if (halfOwed && sincePulse >= pulseSamples / 2)
        {
            halfOwed = false;
            return true;
        }
        return false;
    }

    if (settings.source == fromMidi)
        return false; // no MIDI clock is coming in

    if (! going)
    {
        phase = 1.0; // the first step comes the moment it starts
        return false;
    }
    const double fm = settings.sliders[clockFm] * std::clamp (bay.read (inClockFm), 0.0f, 10.0f) * 0.1f;
    phase += settings.sliders[clockRate] / 60.0 * stepsPerBeat * std::exp2 (2.0 * fm) / sampleRate;
    if (phase < 1.0)
        return false;
    phase = std::min (phase - 1.0, 0.5);
    return true;
}

bool Seq1601Engine::gateStepIsHigh (int bus) const noexcept
{
    if (! going && ! stepHeld)
        return false; // stopped, it lets go of what it plays
    if (settings.gates[(size_t) places[0]] == bus)
        return true;
    return settings.rows == twoEights && settings.gates[(size_t) (rowLength + places[1])] == bus;
}

void Seq1601Engine::tick() noexcept
{
    // ---- Starting and stopping
    const float startVolts = bay.read (inStart), bothVolts = bay.read (inStartStop);
    const bool startNow = startEdge.process (startVolts), bothNow = startStopEdge.process (bothVolts);
    if (settings.startIsGate)
        switchedOn = settings.startHeld || startEdge.isHigh() || startStopEdge.isHigh();
    else
    {
        if (startNow)
            switchedOn = true;
        if (bothNow)
            switchedOn = ! switchedOn;
    }
    if (stopEdge.process (bay.read (inStop)))
        switchedOn = false;
    const bool was = going;
    going = switchedOn && transportPlays && ! clock.isMidiStopped();
    if (going && ! was && settings.source == fromSong && settings.hasHost)
        clock.relock();

    // ---- Stepping
    const bool pulse = readClock();
    if (pulse)
    {
        phase = settings.source == fromClock || (settings.source == fromSong && ! settings.hasHost && ! clock.isMidiClockActive()) ? phase : 0.0;
        sinceStep = 0;
    }
    const bool byHand = stepEdge.process (bay.read (inStep)) || std::exchange (stepPressed, false);
    if ((pulse && going) || byHand)
        advance();
    if (resetEdge.process (bay.read (inReset)))
        goToFirst();
    if (settings.rows == sixteen)
        places[1] = 0;

    // ---- What comes out
    const bool two = settings.rows == twoEights;
    const float width = std::clamp (settings.sliders[pulseWidth] + bay.read (inPwm) * 0.1f, 0.05f, 0.95f);
    clockHigh = going && phase < (double) width;
    const auto gate = [] (bool on) { return on ? gateVolts : 0.0f; };
    bay.write (outSeqA, settings.sliders[(size_t) (step1 + places[0])] * sliderVolts);
    bay.write (outSeqB, two ? settings.sliders[(size_t) (step1 + rowLength + places[1])] * sliderVolts : 0.0f);
    const float transpose = bay.read (inCv);
    const std::array<float, 2> tuned { quantized (bay.read (inA)) + transpose, quantized (bay.read (inB)) + transpose };
    bay.write (outQuantA, tuned[0]);
    bay.write (outQuantB, tuned[1]);

    const bool first = gateStepIsHigh (bus1);
    bay.write (outBus1, gate (first));
    bay.write (outBus2, gate (gateStepIsHigh (bus2)));
    bay.write (outBus3, gate (gateStepIsHigh (bus3)));
    bay.write (outPosition1, gate ((going || stepHeld) && places[0] == 0));
    bay.write (outClock, gate (clockHigh));
    const bool clocked = clockHigh || (stepHeld && ! going);
    bay.write (outClockedGate, gate (clocked && first));
    bay.write (outMidiSwitch, gate (pedal));

    const int perOne = settings.divider == perQuarter24 ? 6 : settings.divider == perQuarter48 ? 12 : 1;
    const double part = phase * perOne;
    const bool syncHigh = settings.divider == perQuarter2 ? (pulses & 1) == 0 : part - std::floor (part) < 0.5;
    bay.write (outSync, gate (going && syncHigh));
    for (const int out : { outMultiple1, outMultiple2, outMultiple3 })
        bay.write (out, bay.read (inMultiple));

    // ---- The notes: a step on GATE BUS 1 plays, as long as the clock is high
    for (size_t row = 0; row < 2; ++row)
    {
        const bool sounds = clocked && (row == 0 || two) && settings.gates[row * rowLength + (size_t) places[row]] == bus1;
        const int now = sounds ? noteOf (tuned[row]) : -1;
        if (now >= 0 && (now != notes[row] || ((pulse && going) || byHand)))
            ++strikes[row];
        notes[row] = now;
    }
}
} // namespace omega::seq1601
