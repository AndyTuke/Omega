#pragma once

#include <Modulation/EdgeDetector.h>
#include <Sequencer/DrumPlayer.h>
#include <Sequencer/MotionPlayer.h>
#include <Sequencer/PulseSteps.h>
#include <Sequencer/StepNotes.h>

namespace omega
{
// The sequencer of a small sixteen-key machine: patterns of up to 64 steps, the knob movements recorded into them, and its two
// SYNC sockets, which carry a pulse for every step or for every second one. An engine calls tick() once per sample.
class MotionSequencer
{
public:
    struct Settings
    {
        bool run = true, hostSync = true, recording = false, syncEverySecondStep = true;
        float shuffle = 0.0f;               // -0.5 to 0.5 of a step
        std::uint32_t recordedKnobs = ~0u;  // a bit for each knob that recording writes down
    };

    MotionSequencer (int patternCount, int voiceCount, int knobCount, std::uint32_t smoothKnobs)
        : moves (voiceCount, knobCount, smoothKnobs), memory (patternCount, voiceCount, moves.numLanes()) {}

    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        player.prepare (sampleRate);
        moves.reset();
        syncEdge.reset();
        stepEdge.reset();
        syncSteps.prepare (sampleRate);
        syncOut = sinceStep = 0;
        stepLength = (int) (0.12 * sampleRate);
        stepsCounted = 0;
    }
    void setSettings (const Settings& s) noexcept // once a block; which pattern plays is asked of patterns()
    {
        settings = s;
        player.setSettings ({ s.run, s.hostSync, s.shuffle, 0 });
        if (! s.recording)
            moves.stopWriting();
        if (! player.isRunning())
            moves.letGo();
    }

    // One sample. True when a step begins: hits() says what plays on it.
    bool tick (double bpm, bool syncIsCabled, float syncVolts) noexcept
    {
        const bool wasRunning = player.isRunning();
        const float steps = syncSteps.next (syncEdge.process (syncVolts), settings.syncEverySecondStep ? 2.0 : 1.0, clockHighVolts);
        sinceStep = std::min (sinceStep + 1, 1 << 28);
        const bool begins = player.next (bpm, syncIsCabled, steps);
        if (begins)
        {
            moves.takeStep (memory, patterns().playingPattern(), player.hits().step);
            sinceStep = 0;
            stepLength = std::max (1, player.currentStepSamples());
        }
        stopped = wasRunning && ! player.isRunning();
        if (stopped)
            moves.reset();

        // SYNC OUT is straight, without the swing.
        if (! player.isRunning())
            stepsCounted = 0;
        if (stepEdge.process (player.isClockHigh() ? clockHighVolts : 0.0f))
            if (! settings.syncEverySecondStep || stepsCounted++ % 2 == 0)
                syncOut = (int) (0.015 * sampleRate);
        syncOut = std::max (0, syncOut - 1);
        return begins;
    }
    const DrumSequencer::Hits& hits() const noexcept { return player.hits(); }
    float syncOutVolts() const noexcept { return syncOut > 0 ? clockHighVolts : 0.0f; }
    bool hasStopped() const noexcept { return stopped; } // on this sample
    bool isRunning() const noexcept { return player.isRunning(); }
    int playingStep() const noexcept { return player.playingStep(); }
    int stepSamples() const noexcept { return stepLength; }
    float throughStep() const noexcept { return std::min (1.0f, (float) std::max (0, sinceStep) / (float) stepLength); }

    // A knob turned by hand: heard at once, whatever was recorded for it on this step, and written down while recording.
    void turn (int voice, int knob, float share) noexcept
    {
        const bool writes = settings.recording && (settings.recordedKnobs >> knob & 1u) != 0 && player.isRunning() && moves.step() >= 0 && ! patterns().hasSong();
        moves.turn (memory, voice, knob, share, writes ? patterns().stepsPlayed (patterns().playingPattern()) : 0);
    }
    // Where a knob is now: held by the sequence, or as the panel has it.
    float knob (int voice, int which, float onPanel) const noexcept
    {
        if (! moves.holds (voice, which))
            return onPanel;
        const float from = moves.from (voice, which);
        return from + throughStep() * (moves.to (voice, which) - from);
    }
    // A pad played by hand: written down where it falls while recording. The step, or -1.
    int record (int voice) noexcept
    {
        const int step = settings.recording && ! patterns().hasSong() ? player.stepForHit (voice) : -1;
        if (step >= 0)
            patterns().setHit (patterns().playingPattern(), voice, step, true);
        return step;
    }

    DrumSequencer& patterns() noexcept { return player.patterns(); }
    const DrumSequencer& patterns() const noexcept { return player.patterns(); }
    MotionMemory& motion() noexcept { return memory; }
    const MotionMemory& motion() const noexcept { return memory; }
    MotionPlayer& motions() noexcept { return moves; }
    DrumPlayer& drums() noexcept { return player; }
    TransportClock& transport() noexcept { return player.transport(); }

    void attachNotes (StepNotes& n) noexcept { notes = &n; } // the engine's, to be copied with the steps
    void copyPattern (int from, int to) noexcept
    {
        patterns().setPattern (to, patterns().pattern (from));
        memory.copy (from, to);
        if (notes != nullptr)
            notes->copy (from, to);
    }
    // Twice as long, the second half the same as the first. False when that is too long.
    bool doublePattern (int index) noexcept
    {
        auto p = patterns().pattern (index);
        const int length = p.length;
        if (! p.repeat())
            return false;
        memory.repeat (index, length);
        if (notes != nullptr)
            notes->repeat (index, length);
        patterns().setPattern (index, p);
        return true;
    }

    // Everything one step later (way 1) or earlier (-1).
    void shiftPattern (int index, int way) noexcept
    {
        auto p = patterns().pattern (index);
        p.shift (way);
        memory.shift (index, p.length, way);
        if (notes != nullptr)
            notes->shift (index, p.length, way);
        patterns().setPattern (index, p);
    }

private:
    Settings settings;
    DrumPlayer player;
    MotionPlayer moves;
    MotionMemory memory;
    StepNotes* notes = nullptr;
    EdgeDetector syncEdge, stepEdge;
    PulseSteps syncSteps;
    double sampleRate = 96000.0;
    int sinceStep = 0, stepLength = 12000, syncOut = 0;
    unsigned stepsCounted = 0;
    bool stopped = false;
};
} // namespace omega
