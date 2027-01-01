#pragma once

#include <Sequencer/StepClock.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

namespace omega
{
// Where it is in the song, in beats, for sequencers whose lines all go at speeds of their own: StepClock's own clock, the
// song, MIDI clock or pulses at a socket, and what is between two pulses filled in. Once a sample: run(), then advance().
class BeatClock
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        clock.prepare (sampleRate);
        now = before = 0.0;
        steps = -1;
        going = continuing = false;
    }
    // pulses: of the socket, to a beat.
    void setSource (int source, int pulses, bool hasHost) noexcept
    {
        const int wanted = source == StepClock::fromTrigger ? pulses : 24;
        clock.setSource (source, StepClock::perStep, hasHost);
        if (std::exchange (perBeat, wanted) != wanted)
            steps = (std::int64_t) std::floor (now * wanted);
        clock.setStepsPerBeat (perBeat);
    }
    void toStart() noexcept { steps = -1; now = 0.0; }
    void setContinuing() noexcept { continuing = true; } // MIDI's Continue: goes on from where it is

    struct Run { bool isGoing, begins, ends, fromStart; }; // the last: it begins, and at the beginning
    Run run() noexcept
    {
        const bool was = std::exchange (going, clock.run()), begins = going && ! was;
        return { going, begins, was && ! going, begins && ! clock.followsSong() && ! std::exchange (continuing, false) };
    }
    // True when it is somewhere else now, not just a little further on.
    bool advance (float volts, double tempo) noexcept
    {
        const bool pulse = clock.next (volts, tempo / 60.0 * perBeat, going);
        std::int64_t last = 0;
        const bool jumped = clock.takePlace (last);
        if (jumped)
            steps = last;
        if (! going)
            return false;
        if (pulse)
            ++steps;
        before = now;
        now = std::max (0.0, ((double) steps + clock.phase()) / perBeat);
        if (jumped || now < before - 0.05)
            return true;
        if (now > before)
            perSample = now - before;
        return false;
    }
    bool hasPlace() const noexcept { return steps >= 0; } // false until its first pulse
    double beat() const noexcept { return now; }
    double lastBeat() const noexcept { return before; }
    double beatsPerSample() const noexcept { return perSample; } // 0 until it has run
    double tempo (double otherwise) const noexcept { return perSample > 0.0 ? perSample * sampleRate * 60.0 : otherwise; }
    bool isInFirstPart (double pulses) const noexcept // of a square wave of so many to a beat, for a clock socket
    {
        const double part = now * pulses;
        return clock.isRunning() && part - std::floor (part) < 0.5;
    }
    StepClock& source() noexcept { return clock; }
    const StepClock& source() const noexcept { return clock; }

private:
    StepClock clock;
    double sampleRate = 96000.0, now = 0.0, before = 0.0, perSample = 0.0;
    int perBeat = 24;
    std::int64_t steps = -1;
    bool going = false, continuing = false;
};
} // namespace omega
