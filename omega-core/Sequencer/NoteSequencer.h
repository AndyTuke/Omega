#pragma once

#include <Sequencer/NotePatterns.h>
#include <Sequencer/TimelineLock.h>

#include <algorithm>
#include <cmath>

namespace omega
{
// The play head over a NotePattern: a pulse moves it on, and it gives each step's gate with its length, ratchets and ties.
// Whose pulse that is, and what the notes play, is the engine's business. Every sample: pulse() if the clock rose, then next().
class NoteSequencer
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        period = sampleRate / 8.0;
        into = 0.0;
        sinceClock = 0;
    }

    // Back to the start: the next pulse plays step 1.
    void reset (int length = 1) noexcept
    {
        at = std::max (1, length) - 1;
        pending = -1;
        armed = true;
        pulses = 0;
        active = false;
    }
    void forgetInterval() noexcept { sinceClock = -1; } // the clock stood still: the next interval is no tempo
    void silence() noexcept { active = false; }

    // Follow the song: sit on the step its last pulse played, so that the next pulse plays the one after.
    void sitOn (std::int64_t lastPulse, int length, bool backwards = false) noexcept
    {
        armed = false;
        at = TimelineLock::wrap (backwards ? -2 - lastPulse : lastPulse, std::max (1, length));
        pending = -1;
        pulses = TimelineLock::wrap (lastPulse + 1, 4); // keeps the divided clocks on the beat
    }

    // Swing delays every second step (or, negative, the other ones) by up to half a step. True when a step begins now.
    bool pulse (const NotePattern& pattern, bool hold, float swing, bool backwards = false) noexcept
    {
        if (sinceClock > 0)
            period = 0.5 * period + 0.5 * (double) sinceClock;
        sinceClock = 0;
        ++pulses;

        const int length = std::max<int> (1, pattern.length);
        if (armed)
            wanted = backwards ? length - 1 : 0;
        else
            wanted = hold ? at : (at + (backwards ? length - 1 : 1)) % length;
        armed = false;

        const bool odd = (wanted & 1) != 0;
        const bool late = (swing > 0.0f && odd) || (swing < 0.0f && ! odd);
        const int wait = late ? (int) (std::fabs (swing) * 0.5 * period) : 0;
        if (wait > 0)
        {
            pending = wait;
            return false;
        }
        begin (pattern);
        return true;
    }

    // One sample on. True when a step that swing held back begins.
    bool next (const NotePattern& pattern) noexcept
    {
        if (sinceClock >= 0)
            ++sinceClock;
        const bool began = pending >= 0 && --pending < 0;
        if (began)
            begin (pattern);
        into += 1.0;
        return began;
    }

    bool gate() const noexcept
    {
        if (! active || now.rest)
            return false;
        const int ratchets = std::clamp<int> (now.ratchet, 1, 4);
        const double part = period / (double) ratchets;
        const bool tie = now.gateLength >= 8;
        const int k = (int) (into / part);
        if (k >= ratchets)
            return tie && ratchets == 1; // a tie carries on until the next step starts
        const double share = tie ? (ratchets > 1 ? 0.9 : 1.0) : (double) now.gateLength / 8.0;
        return into - (double) k * part < part * share || (tie && ratchets == 1);
    }

    const NoteStep& step() const noexcept { return now; }
    int place() const noexcept { return at; }
    int pulsesPlayed() const noexcept { return pulses; }
    double progress() const noexcept { return std::clamp (into / period, 0.0, 1.0); }
    double samplesInto() const noexcept { return into; }
    double samplesPerPulse() const noexcept { return period; }

private:
    void begin (const NotePattern& pattern) noexcept
    {
        at = wanted;
        now = pattern.steps[(size_t) std::clamp (at, 0, NotePattern::maxSteps - 1)];
        into = 0.0;
        active = true;
    }

    double sampleRate = 96000.0, period = 12000.0, into = 0.0;
    int at = 0, wanted = 0, pending = -1, sinceClock = 0, pulses = 0;
    bool armed = true, active = false;
    NoteStep now;
};
} // namespace omega
