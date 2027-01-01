// Unit tests for the quantiser and the clocks. Plain executable, run by CTest.

#include <Sequencer/BeatClock.h>
#include <Sequencer/Clock.h>
#include <Sequencer/Quantizer.h>
#include <Sequencer/Random.h>
#include <Sequencer/RowNotes.h>
#include <Sequencer/StepClock.h>
#include <Sequencer/TimelineLock.h>
#include <Sequencer/TransportClock.h>
#include <Sequencer/TuningQuantizer.h>

#include "TestSupport.h"

#include <cmath>
#include <string>

namespace
{
int failures = 0;

constexpr float semitone = 1.0f / 12.0f;

bool near (float a, float b) { return std::fabs (a - b) < 1.0e-5f; }

omega::Quantizer quantizerIn (omega::Scale scale, float root = 0.0f)
{
    omega::Quantizer q;
    q.setScale (scale);
    q.setRootSemitones (root);
    return q;
}

void unquantisedPassesThrough()
{
    const auto q = quantizerIn (omega::Scale::unquantised);
    CHECK (q.process (0.1234f) == 0.1234f);
    CHECK (q.process (-3.3f) == -3.3f);
}

void majorSnapsToNearestNoteAndTiesGoLow()
{
    const auto q = quantizerIn (omega::Scale::major);
    CHECK (near (q.process (0.0f), 0.0f));
    CHECK (near (q.process (0.45f * semitone), 0.0f));
    CHECK (near (q.process (1.0f * semitone), 0.0f));        // C# sits between C and D: lower wins
    CHECK (near (q.process (3.0f * semitone), 2 * semitone)); // D# between D and E
    CHECK (near (q.process (6.0f * semitone), 5 * semitone)); // F# between F and G
    CHECK (near (q.process (11.4f * semitone), 11 * semitone));
}

void chromaticRoundsToSemitones()
{
    const auto q = quantizerIn (omega::Scale::chromatic);
    CHECK (near (q.process (2.4f * semitone), 2 * semitone));
    CHECK (near (q.process (2.6f * semitone), 3 * semitone));
}

void negativeVoltagesQuantiseAcrossOctaves()
{
    const auto q = quantizerIn (omega::Scale::major);
    CHECK (near (q.process (-1.0f * semitone), -1 * semitone)); // B below the root is in the scale
    CHECK (near (q.process (-2.0f * semitone), -3 * semitone)); // A# ties; lower wins
    CHECK (near (q.process (-12.3f * semitone), -12 * semitone));
}

void notesJustBelowTheNextRootRoundUpAnOctave()
{
    const auto q = quantizerIn (omega::Scale::pentatonic); // 0 2 4 7 9
    CHECK (near (q.process (11.6f * semitone), 1.0f));       // closest note is the next octave's root
    CHECK (near (q.process (10.0f * semitone), 9 * semitone)); // tie between 9 and 12... 10 is nearer 9
}

void rootOffsetTransposesTheScale()
{
    const auto q = quantizerIn (omega::Scale::major, 2.0f); // D major
    CHECK (near (q.process (2 * semitone), 2 * semitone));
    CHECK (near (q.process (4 * semitone), 4 * semitone));   // E is a degree of D major
    CHECK (near (q.process (3.2f * semitone), 4 * semitone));
    CHECK (near (q.process (3.0f * semitone), 2 * semitone)); // tie: lower
}

void everyScaleOnlyOutputsItsOwnNotes()
{
    for (int s = 1; s < (int) omega::Scale::count; ++s)
    {
        const auto mask = omega::scaleTable[(size_t) s].noteMask;
        CHECK ((mask & 1u) != 0); // every scale contains its root

        const auto q = quantizerIn ((omega::Scale) s);
        for (float v = -5.0f; v <= 5.0f; v += 0.0137f)
        {
            const float out = q.process (v) * 12.0f;
            const float rounded = std::round (out);
            const int pitchClass = ((int) rounded % 12 + 12) % 12;
            CHECK (std::fabs (out - rounded) < 1.0e-3f);
            CHECK ((mask & (1u << pitchClass)) != 0);
        }
    }
}

void sixteenModesWithNames()
{
    CHECK ((int) omega::Scale::count == 16);
    CHECK (std::string (omega::scaleTable[2].name) == "Major");
}

int risingEdges (omega::InternalClock& clock, int samples, double* dutyOut = nullptr)
{
    omega::EdgeDetector edge;
    int edges = 0, high = 0;
    for (int i = 0; i < samples; ++i)
    {
        const float v = clock.next();
        if (edge.process (v)) ++edges;
        if (v > 0.0f) ++high;
    }
    if (dutyOut) *dutyOut = (double) high / samples;
    return edges;
}

void internalClockRunsAtItsRate()
{
    omega::InternalClock clock;
    clock.prepare (48000.0);
    clock.setRateHz (1000.0);
    double duty = 0.0;
    const int edges = risingEdges (clock, 48000, &duty);
    CHECK (edges >= 999 && edges <= 1001);
    CHECK (std::fabs (duty - 0.5) < 0.01);
}

void internalClockStartsHighAndStaysLowAtZeroRate()
{
    omega::InternalClock clock;
    clock.prepare (48000.0);
    clock.setRateHz (100.0);
    CHECK (clock.next() > 0.0f);

    omega::InternalClock still;
    still.prepare (48000.0);
    still.setRateHz (0.0);
    CHECK (risingEdges (still, 1000) == 0);
    CHECK (still.next() == 0.0f);
}

void internalClockCapsTheRate()
{
    omega::InternalClock clock;
    clock.prepare (48000.0);
    clock.setRateHz (1.0e9);
    const int edges = risingEdges (clock, 48000);
    CHECK (edges <= 12001);
}

void dividerPassesEveryNthPulse()
{
    omega::InternalClock clock;
    clock.prepare (48000.0);
    clock.setRateHz (1000.0);
    omega::ClockDivider divider;
    divider.setDivision (4);

    omega::EdgeDetector edge;
    int edges = 0;
    for (int i = 0; i < 48000; ++i)
        if (edge.process (divider.process (clock.next())))
            ++edges;
    CHECK (edges >= 249 && edges <= 251);
}

void dividerByOnePassesEverything()
{
    omega::InternalClock clock;
    clock.prepare (48000.0);
    clock.setRateHz (500.0);
    omega::ClockDivider divider;
    divider.setDivision (1);

    omega::EdgeDetector edge;
    int edges = 0;
    for (int i = 0; i < 48000; ++i)
        if (edge.process (divider.process (clock.next())))
            ++edges;
    CHECK (edges >= 499 && edges <= 501);
}

void dividerFirstPulseIsThePassedOne()
{
    omega::ClockDivider divider;
    divider.setDivision (3);
    int passed = 0;
    for (int pulse = 0; pulse < 6; ++pulse)
    {
        const bool high = divider.process (5.0f) > 0.0f;
        divider.process (0.0f);
        if (high) passed |= 1 << pulse;
    }
    CHECK (passed == 0b001001); // pulses 0 and 3
}

void hostClockFollowsThePosition()
{
    omega::HostClock host;
    host.setPulsesPerQuarter (4.0);

    omega::EdgeDetector edge;
    int edges = 0;
    for (int i = 0; i < 20000; ++i)
        if (edge.process (host.at (i * 2.0 / 20000.0, true))) // two quarter notes
            ++edges;
    CHECK (edges == 8);
}

void hostClockIsSilentWhenStoppedAndHandlesJumps()
{
    omega::HostClock host;
    host.setPulsesPerQuarter (4.0);
    CHECK (host.at (1.0, false) == 0.0f);
    CHECK (host.at (1.0, true) > 0.0f);     // exactly on a pulse
    CHECK (host.at (1.1, true) > 0.0f);     // 4.4 pulses in: first half of a pulse, still high
    CHECK (host.at (1.15, true) == 0.0f);   // 4.6 pulses in: second half, low
}

// --- Tuning quantizer ---

void equalTemperamentSnapsToSemitones()
{
    CHECK (near (omega::quantizeTuning (0.30f, omega::Tuning::et12), 4.0f / 12.0f));
    CHECK (near (omega::quantizeTuning (-0.51f, omega::Tuning::et12), -6.0f / 12.0f));
    CHECK (near (omega::quantizeTuning (0.123f, omega::Tuning::off), 0.123f));
}

void majorScaleTuningsOnlyUseMajorNotes()
{
    // 1 semitone is not a major-scale note: it lands on the root or the second, never in between.
    const float et = omega::quantizeTuning (1.0f / 12.0f * 0.9f, omega::Tuning::et8);
    CHECK (near (et, 0.0f) || near (et, 2.0f / 12.0f));
    // Just major third = 5/4, not the equal-tempered 4 semitones.
    CHECK (near (omega::quantizeTuning (0.32f, omega::Tuning::ji8), std::log2 (5.0f / 4.0f)));
    CHECK (near (omega::quantizeTuning (0.58f, omega::Tuning::ji8), std::log2 (3.0f / 2.0f)));
    // Just intonation's fifth is a little wider than the equal-tempered one.
    CHECK (omega::quantizeTuning (0.58f, omega::Tuning::ji12) > 7.0f / 12.0f);
    // Octaves repeat.
    CHECK (near (omega::quantizeTuning (1.32f, omega::Tuning::ji8), 1.0f + std::log2 (5.0f / 4.0f)));
    CHECK (near (omega::quantizeTuning (0.97f, omega::Tuning::ji8), 1.0f));
}

// --- Transport clock ---

int risingEdges (omega::TransportClock& clock, int samples)
{
    int edges = 0;
    bool wasHigh = false;
    for (int i = 0; i < samples; ++i)
    {
        const bool high = clock.next() > 2.5f;
        edges += (high && ! wasHigh) ? 1 : 0;
        wasHigh = high;
    }
    return edges;
}

void transportClockFreeRunsOnItsOwn()
{
    omega::TransportClock clock;
    clock.prepare (48000.0);
    clock.setInternalRateHz (8.0);
    clock.setHostSync (false, 4.0);
    CHECK (risingEdges (clock, 48000) == 8);
}

void transportClockFollowsTheHostWhenSynced()
{
    omega::TransportClock clock;
    clock.prepare (48000.0);
    clock.setHostSync (true, 4.0);
    clock.setHostTransport (0.0, 120.0, true);
    CHECK (risingEdges (clock, 48000) == 8); // 120 BPM = 2 beats a second, 4 pulses a beat
    clock.setHostTransport (0.0, 120.0, false);
    CHECK (risingEdges (clock, 48000) == 0);
}

// The first pulse's gate cannot be measured from the silence before it: it would hide the second step.
void transportClockPlaysEveryStepAfterASilence()
{
    omega::TransportClock clock;
    clock.prepare (48000.0);
    clock.setHostSync (false, 4.0);
    clock.setInternalRateHz (0.001);
    risingEdges (clock, 100000);
    int edges = 0;
    bool wasHigh = false;
    for (int i = 0; i < 24000; ++i) // four steps
    {
        if (i % 1000 == 0)
            clock.midiClockPulse();
        const bool high = clock.next() > 2.5f;
        edges += high && ! wasHigh;
        wasHigh = high;
    }
    CHECK (edges == 4);
}

void transportClockMidiClockOverridesAndStops()
{
    omega::TransportClock clock;
    clock.prepare (48000.0);
    clock.setHostSync (false, 4.0);
    clock.setInternalRateHz (1.0);

    // 120 BPM: a MIDI pulse every 1/48 s = 1000 samples; 4 steps a beat means one step per 6 pulses.
    int edges = 0;
    bool wasHigh = false;
    for (int i = 0; i < 48000; ++i)
    {
        if (i % 1000 == 0)
            clock.midiClockPulse();
        const bool high = clock.next() > 2.5f;
        edges += (high && ! wasHigh) ? 1 : 0;
        wasHigh = high;
    }
    CHECK (edges >= 7 && edges <= 9);
    CHECK (clock.isMidiClockActive());

    clock.midiStop();
    CHECK (risingEdges (clock, 2000) == 0);

    // The sender's clock goes on while it stands still: silent until a start or a continue. After a silence it plays again.
    const auto clocked = [&clock] (int pulses)
    {
        omega::EdgeDetector edge;
        int count = 0;
        for (int i = 0; i < pulses * 1000; ++i)
        {
            if (i % 1000 == 0)
                clock.midiClockPulse();
            count += edge.process (clock.next());
        }
        return count;
    };
    CHECK (clocked (24) == 0 && clock.isMidiStopped());
    clock.midiContinue();
    CHECK (std::abs (clocked (24) - 4) <= 1);
    clock.midiStop();
    CHECK (clocked (6) == 0);
    clock.midiStart();
    CHECK (std::abs (clocked (24) - 4) <= 1);
    clock.midiStop();
    risingEdges (clock, 30000);
    CHECK (clock.isMidiStopped()); // a clock that falls silent does not undo its stop
    CHECK (std::abs (clocked (24) - 4) <= 1 && ! clock.isMidiStopped());

    clock.midiStop();
    risingEdges (clock, 30000);
    clock.setHostTransport (0.0, 120.0, false);
    CHECK (clock.isMidiStopped());
    clock.setHostTransport (0.0, 120.0, true); // a song that plays does, and so does PLAY
    CHECK (! clock.isMidiStopped());
    clocked (6);
    clock.midiStop();
    clock.relock();
    CHECK (! clock.isMidiStopped());
    risingEdges (clock, 30000);
    clock.midiStop(); // from one whose clock it does not follow
    CHECK (! clock.isMidiStopped());

    // A step to every pulse: none is lost, the second after a silence included.
    clock.setHostSync (false, 24.0);
    risingEdges (clock, 30000);
    CHECK (clocked (24) == 24);
    risingEdges (clock, 30000);
    clock.midiStart();
    CHECK (clocked (24) == 24);
}

void beatClockLosesNoPulseAfterASilence()
{
    // 24 MIDI pulses after the first are one beat, and the silence before them makes no difference.
    omega::BeatClock clock;
    clock.prepare (48000.0);
    clock.setSource (omega::StepClock::fromSong, 24, false);
    const auto samples = [&clock] (int count)
    {
        for (int i = 0; i < count; ++i)
        {
            clock.run();
            clock.advance (0.0f, 120.0);
        }
    };
    clock.source().setRunning (true, true);
    clock.source().midi().midiStop();
    for (int go = 0; go < 2; ++go)
    {
        samples (30000);
        clock.source().midi().midiStart();
        clock.toStart();
        for (int pulse = 0; pulse < 24; ++pulse)
        {
            clock.source().midi().midiClockPulse();
            samples (1000);
        }
        clock.source().midi().midiClockPulse();
        samples (1);
        CHECK (std::abs (clock.beat() - 1.0) < 0.002);
        clock.source().midi().midiStop();
    }
}

void timelineLockTakesATempoChangeForATempoChange()
{
    // The engine counts each block at its starting tempo. A tempo step inside a long block (offline
    // renders send 8192 samples) leaves the count short; that must not be taken for a jump, which
    // would re-place the sequencer and fire a step a second time. A real jump is still a jump.
    omega::TimelineLock lock;
    std::int64_t lastPulse = 0;
    constexpr double rate = 48000.0, block = 8192.0, pulses = 4.0;
    const double seconds = block / rate;

    lock.observe (0.0, 120.0, true, true, pulses, 0.0);
    CHECK (lock.take (lastPulse)); // the transport started

    // 120 bpm, stepping to 160 halfway through the block.
    const double counted = seconds * 120.0 / 60.0;
    const double host = seconds / 2 * 120.0 / 60.0 + seconds / 2 * 160.0 / 60.0;
    lock.observe (host, 160.0, true, true, pulses, counted);
    CHECK (! lock.take (lastPulse));

    // Steady at 160, then a real jump to bar 3.
    const double next = host + seconds * 160.0 / 60.0;
    lock.observe (next, 160.0, true, true, pulses, next);
    CHECK (! lock.take (lastPulse));
    lock.observe (8.0, 160.0, true, true, pulses, next + seconds * 160.0 / 60.0);
    CHECK (lock.take (lastPulse) && lastPulse == 31); // pulse 32 is on the beat, still to play

    // A host position that is not a number is ignored.
    lock.observe (std::nan (""), 160.0, true, true, pulses, 9.0);
    CHECK (! lock.take (lastPulse));
}

void transportClockTakesATempoStepForATempoChange()
{
    // The same tempo step, through the clock the three synths use: it counts the block at its
    // starting tempo and must hand the host's new tempo to its lock, or the step reads as a jump.
    constexpr double rate = 48000.0;
    constexpr int block = 8192;
    const double seconds = block / rate;
    omega::TransportClock clock;
    clock.prepare (rate);
    clock.setHostSync (true, 4.0);
    std::int64_t lastPulse = 0;

    clock.setHostTransport (0.0, 120.0, true);
    CHECK (clock.takeTimelineLock (lastPulse) && lastPulse == -1); // started at bar 1, no pulse played yet
    for (int i = 0; i < block; ++i)
        clock.next();

    // 120 bpm, stepping to 160 halfway through the block.
    const double host = seconds / 2 * 120.0 / 60.0 + seconds / 2 * 160.0 / 60.0;
    clock.setHostTransport (host, 160.0, true);
    CHECK (! clock.takeTimelineLock (lastPulse));

    // A real jump, to bar 5, is still taken: quarter 16 at 4 pulses a quarter is pulse 64.
    for (int i = 0; i < block; ++i)
        clock.next();
    clock.setHostTransport (16.0, 160.0, true);
    CHECK (clock.takeTimelineLock (lastPulse) && lastPulse == 63);
}

void transportClockLeavesTheTimelineAloneUnderMidiClock()
{
    // While MIDI clock is running, or host sync is off, the host's position does not place the
    // sequencer, even when it jumps. Once MIDI clock falls silent the host's timeline takes over.
    omega::TransportClock clock;
    clock.prepare (48000.0);
    clock.setHostSync (true, 4.0);
    std::int64_t lastPulse = 0;
    clock.midiClockPulse();
    clock.setHostTransport (0.0, 120.0, true);
    CHECK (! clock.takeTimelineLock (lastPulse));
    clock.setHostTransport (8.0, 120.0, true);
    CHECK (! clock.takeTimelineLock (lastPulse));

    // A quarter of a second with no pulse (silenceAfter) ends MIDI clock.
    for (int i = 0; i < 13000; ++i)
        clock.next();
    clock.setHostTransport (8.0, 120.0, true);
    CHECK (clock.takeTimelineLock (lastPulse) && lastPulse == 31);

    omega::TransportClock unsynced;
    unsynced.prepare (48000.0);
    unsynced.setHostSync (false, 4.0);
    unsynced.setHostTransport (8.0, 120.0, true);
    CHECK (! unsynced.takeTimelineLock (lastPulse));
}

void aScaleOfOnesOwnKeepsToItsNotes()
{
    omega::Quantizer q;
    q.setNotes ((1u << 0) | (1u << 7));
    CHECK (near (q.process (3.0f * semitone), 0.0f) && near (q.process (4.0f * semitone), 7.0f * semitone) && near (q.process (10.0f * semitone), 1.0f));
    q.setNotes (0);
    CHECK (q.process (0.1234f) == 0.1234f);
}

// The same place in the song, the same number; another place, track or purpose, another.
void luckDependsOnlyOnThePlace()
{
    double sum = 0.0;
    for (int i = 0; i < 4000; ++i)
    {
        const float l = omega::luck (i, 1, 7);
        CHECK (l >= 0.0f && l < 1.0f && l == omega::luck (i, 1, 7));
        sum += (double) l;
    }
    CHECK (std::fabs (sum / 4000.0 - 0.5) < 0.02);
    CHECK (omega::luck (5, 0, 7) != omega::luck (5, 1, 7) && omega::luck (5, 0, 7) != omega::luck (5, 0, 8));
}

void rowNotesStrikeOncePerStep()
{
    omega::RowNotes rows;
    const auto run = [&rows] (int a, int b) { for (int i = 0; i < 10; ++i) rows.process ({ a, b }); };
    rows.stepped();
    run (40, -1);
    CHECK (rows.note (0) == 40 && rows.note (1) == -1 && rows.strike (0) == 1 && rows.strike (1) == 0);
    run (40, -1);
    CHECK (rows.strike (0) == 1);
    rows.stepped(); // the same note again
    run (40, 52);
    CHECK (rows.strike (0) == 2 && rows.strike (1) == 1);
    run (41, -1); // a knob turned while it sounds
    CHECK (rows.note (0) == 41 && rows.strike (0) == 3 && rows.note (1) == -1);
    CHECK (omega::noteFromVolts (0.0f) == omega::noteAtZeroVolts && omega::noteFromVolts (-9.0f) == 0 && omega::noteFromVolts (20.0f) == 127);
}

// One, two or four steps to a beat of the song.
void stepClockCountsStepsToABeat()
{
    for (const double steps : { 1.0, 2.0, 4.0 })
    {
        omega::StepClock clock;
        clock.prepare (48000.0);
        clock.setStepsPerBeat (steps);
        clock.setSource (omega::StepClock::fromSong, omega::StepClock::perStep, true);
        clock.setRunning (true, true);
        int count = 0;
        for (int block = 0; block < 400; ++block) // eight beats at 120
        {
            clock.setHostTransport (block * 0.02, 120.0, true);
            for (int i = 0; i < 480; ++i)
                count += clock.next (0.0f, 1.0, clock.run());
        }
        CHECK (std::abs (count - (int) (8.0 * steps)) <= 1);
    }
}
} // namespace

int main()
{
    unquantisedPassesThrough();
    majorSnapsToNearestNoteAndTiesGoLow();
    chromaticRoundsToSemitones();
    negativeVoltagesQuantiseAcrossOctaves();
    notesJustBelowTheNextRootRoundUpAnOctave();
    rootOffsetTransposesTheScale();
    everyScaleOnlyOutputsItsOwnNotes();
    sixteenModesWithNames();
    internalClockRunsAtItsRate();
    internalClockStartsHighAndStaysLowAtZeroRate();
    internalClockCapsTheRate();
    dividerPassesEveryNthPulse();
    dividerByOnePassesEverything();
    dividerFirstPulseIsThePassedOne();
    hostClockFollowsThePosition();
    hostClockIsSilentWhenStoppedAndHandlesJumps();
    equalTemperamentSnapsToSemitones();
    majorScaleTuningsOnlyUseMajorNotes();
    transportClockFreeRunsOnItsOwn();
    transportClockFollowsTheHostWhenSynced();
    transportClockMidiClockOverridesAndStops();
    transportClockPlaysEveryStepAfterASilence();
    beatClockLosesNoPulseAfterASilence();
    timelineLockTakesATempoChangeForATempoChange();
    transportClockTakesATempoStepForATempoChange();
    transportClockLeavesTheTimelineAloneUnderMidiClock();
    aScaleOfOnesOwnKeepsToItsNotes();
    luckDependsOnlyOnThePlace();
    rowNotesStrikeOncePerStep();
    stepClockCountsStepsToABeat();

    std::printf (failures == 0 ? "All sequencer core tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
