#pragma once

#include <Modulation/EdgeDetector.h>
#include <Sequencer/DrumSequencer.h>
#include <Sequencer/Random.h>
#include <Sequencer/TransportClock.h>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace omega
{
// The order steps come in: one after another; there and then all the way back; or each time one on, two on, one back or the same
// again, by chances that are drawn afresh whenever this begins.
enum class StepOrder { forward, bounce, wander };

// Plays a DrumSequencer in time: START and STOP, the host's timeline, MIDI clock, a sync jack or its own tempo, with
// swing, and finds the step a drum played by hand belongs to. Audio thread only, but for the patterns themselves.
class DrumPlayer
{
public:
    struct Settings
    {
        bool run = true, hostSync = true;
        float swing = 0.0f; // how late every second step comes, as a share of a step: -0.5 to 0.75; below 0 it comes early
        int repeat = 0;     // above 0, the last so many steps go round and round; the pattern counts on underneath
        int divide = 1;     // 2 or 4: half or a quarter as fast as the patterns say, whatever clock it follows
        bool warp = false;  // steps that are left out make the others longer, so that the pattern still takes as long
        StepOrder order = StepOrder::forward; // whatever it is, the pattern counts on underneath
    };

    DrumSequencer& patterns() noexcept { return drums; }
    const DrumSequencer& patterns() const noexcept { return drums; }
    TransportClock& transport() noexcept { return clock; }

    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        clock.prepare (sampleRate);
        clockEdge.reset();
        drums.rewind();
        sinceStep = sincePulse = 0;
        isAhead = false;
        stepSamples = (int) (0.12 * sampleRate);
        running = restartWanted = rateChanged = false;
        forget();
    }

    // Once per block.
    void setSettings (const Settings& s) noexcept
    {
        if (s.run && ! settings.run)
            clock.forgetStop();
        if (s.order == StepOrder::wander && settings.order != s.order)
            drawChances();
        settings = s;
        settings.swing = std::clamp (settings.swing, -0.5f, 0.75f);
        if (const double now = stepsWanted(); now != stepsPerQuarter)
        {
            stepsPerQuarter = now;
            rateChanged = true;
        }
        clock.setHostSync (settings.hostSync, stepsPerQuarter);
    }

    void setHostTransport (double ppq, double bpm, bool playing) noexcept
    {
        hostBpm = bpm;
        clock.setHostTransport (ppq, bpm, playing);
    }

    void rejoinHost() noexcept { clock.rejoin(); } // a preset or a project replaced the patterns: back to the song's step
    void midiStart() noexcept { clock.midiStart(); drums.rewind(); isAhead = false; forget(); } // the next clock plays step 1

    void backToFirst() noexcept { drums.rewind(); isAhead = false; forget(); } // the next pulse plays step 1

    // One sample. True when a step sounds now: hits() says what plays on it, perhaps nothing. `bpm` is the instrument's
    // own tempo; while `external`, the steps come from syncVolts instead of any other clock.
    bool next (double bpm, bool external, float syncVolts) noexcept
    {
        const bool followsHost = settings.hostSync && ! external;
        const bool shouldRun = settings.run && ! clock.isMidiStopped();
        if (shouldRun && ! running && ! followsHost)
            restartWanted = true;
        running = shouldRun;
        if (! running)
            forget();
        if (restartWanted && ! followsHost)
        {
            drums.rewind();
            isAhead = false;
            clock.restartInternal(); // START plays its first step at once
            clockEdge.reset();
        }
        restartWanted = false; // following the host, the song says which step it is

        clock.setInternalRateHz (bpm / 60.0 * stepsPerQuarter);
        const float generated = clock.next();
        const float volts = external ? syncVolts : generated;

        std::int64_t lastPulse = 0;
        if (clock.takeTimelineLock (lastPulse) && ! external)
        {
            if (rateChanged && clockEdge.isHigh() && volts > EdgeDetector::highThreshold)
                drums.place (lastPulse + 1, stepsPerQuarter); // the steps changed size on a step that has just played: do not play it again
            else
            {
                drums.place (lastPulse, stepsPerQuarter);
                clockEdge.reset();           // a pulse already high at the new place still counts as this one
            }
            rateChanged = isAhead = false;
            forget();
            if (const double now = stepsWanted(); drums.hasSong() && now != stepsPerQuarter) // another part of the song, with steps of another size: placed again by those
            {
                stepsPerQuarter = now;
                clock.setHostSync (settings.hostSync, now);
            }
        }

        sinceStep = std::min (sinceStep + 1, 1 << 28);
        sincePulse = std::min (sincePulse + 1, 1 << 28);
        const bool stepped = clockEdge.process (volts);
        if (stepped && (running || followsHost)) // the song goes on counting while stopped, so START falls in with it
        {
            // How long a step is: from the tempo when it is known, else from the last two pulses of whatever sends them.
            const double known = external || clock.isMidiClockActive() ? 0.0 : settings.hostSync ? hostBpm : bpm;
            if (known > 0.0 || ! firstStep)
                stepSamples = (int) std::clamp (known > 0.0 ? sampleRate * 60.0 / (known * stepsPerQuarter) : (double) sincePulse, 0.01 * sampleRate, sampleRate);
            const bool lengthIsKnown = known > 0.0 || ! firstStep;
            firstStep = false;
            sinceStep = sincePulse = 0;
            earlyIn = 0;
            if (isAhead)
                isAhead = false; // this one came early, and has played
            else
            {
                advance();
                const int early = -lateness (drums.nextStep());
                if (running && lengthIsKnown && early > 0)
                    earlyIn = stepSamples - early;
            }
        }
        else if (earlyIn > 0 && --earlyIn == 0)
        {
            advance();
            isAhead = true;
            sinceStep = lateness (drums.playingStep()); // below 0, until its pulse
        }
        return lateBy > 0 && --lateBy == 0;
    }

    const DrumSequencer::Hits& hits() const noexcept { return due; }

    // The step a drum played by hand right now belongs to, the nearest one; -1 while stopped. When that is the step
    // still to come, it will not play this voice: it has just sounded.
    int stepForHit (int voice) noexcept
    {
        const int step = drums.playingStep();
        if (! running || step < 0)
            return -1;
        if (settings.order != StepOrder::forward)
            return playingStep(); // nobody knows the next
        const int next = drums.nextStep();
        if (sinceStep * 2 <= lateness (step) + stepSamples + lateness (next))
            return step;
        if (skipStep != next)
            skipVoices = 0;
        skipStep = next;
        skipVoices |= 1u << voice;
        return next;
    }

    // How far into the step now sounding, counting its swing, in steps; below 0 before a late one, -1 while stopped.
    float placeInStep() const noexcept
    {
        const int step = drums.playingStep();
        return running && step >= 0 ? (float) (sinceStep - lateness (step)) / (float) stepSamples : -1.0f;
    }

    bool isRunning() const noexcept { return running; }
    int playingStep() const noexcept { return ! running ? -1 : settings.order != StepOrder::forward && drums.playingStep() >= 0 ? wandered : drums.playingStep(); }
    int currentStepSamples() const noexcept { return stepSamples; }
    double stepsPerBeat() const noexcept { return stepsPerQuarter; }
    // How many of the pattern's steps are not left out, as a share of them all.
    double activeShare() const noexcept
    {
        const int now = drums.playingPattern();
        return (double) std::max (1, drums.stepsPlayed (now)) / std::max (1, drums.lengthOf (now));
    }
    bool isClockHigh() const noexcept { return running && clockEdge.isHigh(); } // for a CLOCK jack: straight, without the swing

private:
    double stepsWanted() const noexcept
    {
        const double plain = std::max (1, drums.stepsPerQuarter() / settings.divide);
        return settings.warp ? plain * activeShare() : plain;
    }
    // Swing holds back every second step, or below 0 brings it forward. Triplets have none to move.
    int lateness (int step) const noexcept
    {
        const int whole = (int) stepsPerQuarter;
        return step % 2 == 1 && (double) whole == stepsPerQuarter && whole % 2 == 0 && whole % 3 != 0 ? (int) (settings.swing * (float) stepSamples) : 0;
    }
    void drawChances() noexcept
    {
        float all = 0.0f;
        for (auto& c : chances)
            all += c = 0.1f + random.nextUnit();
        for (auto& c : chances)
            c /= all;
    }
    // The pattern's next step.
    void advance() noexcept
    {
        auto fresh = drums.pulse();
        if (fresh.step == skipStep)
            fresh.voices &= ~skipVoices;
        if (settings.repeat != repeating)
        {
            repeating = settings.repeat;
            repeated = 0;
            repeatFrom = fresh.step - repeating;
        }
        if (repeating > 0)
            fresh = drums.hitsOn (TimelineLock::wrap (repeatFrom + repeated++ % repeating, drums.lengthOf (drums.playingPattern())));
        const int inOrder = drums.numberOf (fresh.step), count = drums.stepsPlayed (drums.playingPattern());
        if (settings.order == StepOrder::bounce && drums.timesRound() % 2 != 0)
            fresh = drums.hitsOn (drums.stepNumbered (count - 1 - inOrder));
        else if (settings.order == StepOrder::wander && wandered >= 0)
        {
            float left = random.nextUnit();
            size_t move = 0;
            while (move + 1 < chances.size() && left >= chances[move])
                left -= chances[move++];
            static constexpr int moves[] = { 1, 2, -1, 0 };
            fresh = drums.hitsOn (drums.stepNumbered (TimelineLock::wrap (drums.numberOf (wandered) + moves[move], count)));
        }
        wandered = fresh.step;
        skipVoices = 0;
        skipStep = -1;
        if (const double now = stepsWanted(); now != stepsPerQuarter) // a new pattern with steps of another size
        {
            stepsPerQuarter = now;
            rateChanged = true;
            clock.setHostSync (settings.hostSync, now);
        }
        if (running)
        {
            if (lateBy > 0) // the clock leapt ahead of a swung step: it sounds with this one
            {
                fresh.voices |= due.voices;
                fresh.soft |= due.soft & due.voices;
            }
            due = fresh;
            lateBy = 1 + std::max (0, lateness (drums.playingStep()));
        }
    }
    // Playing stops, or goes on from somewhere else.
    void forget() noexcept { wandered = -1; lateBy = earlyIn = 0; skipVoices = 0; skipStep = -1; firstStep = true; }

    DrumSequencer drums;
    TransportClock clock;
    EdgeDetector clockEdge;
    Settings settings;
    DrumSequencer::Hits due;
    double sampleRate = 96000.0, hostBpm = 120.0;
    double stepsPerQuarter = 4.0;
    int sinceStep = 0, sincePulse = 0, stepSamples = 12000;
    int earlyIn = 0;      // samples until the next step comes before its pulse; 0 when it does not
    bool isAhead = false; // it has, and its pulse is still to come
    int lateBy = 0; // samples until `due` sounds; 0 when nothing waits
    std::uint32_t skipVoices = 0;
    int skipStep = -1;
    int repeating = 0, repeated = 0, repeatFrom = 0;
    int wandered = -1;                                      // the step played last
    std::array<float, 4> chances { 0.4f, 0.2f, 0.2f, 0.2f }; // of one on, two on, one back and the same again
    Random random;
    bool running = false, restartWanted = false, rateChanged = false, firstStep = true;
};
} // namespace omega
