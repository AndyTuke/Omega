#pragma once

#include <Modulation/EdgeDetector.h>
#include <Sequencer/TransportClock.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

namespace omega
{
// The clock of the family's sequencers without a sound of their own (1601, BQ-10), and of the bass line machines: SYNC SOURCE picks its own clock, the
// song (their USB), MIDI clock or pulses at SYNC IN, and SYNC DIVIDER says how many pulses there are to a beat. It gives
// the start of each step and how far through the step it is, so that a gate can be any part of one.
class StepClock
{
public:
    enum Source { fromClock, fromSong, fromMidi, fromTrigger };
    enum Divider { perStep, perQuarter2, perQuarter24, perQuarter48 };

    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        stepSamples = sampleRate / 8.0;
        transport.prepare (sampleRate);
        songEdge.reset();
        syncEdge.reset();
        through = 1.0;
        sincePulse = never;
        pulseSamples = pulseCount = sinceStep = 0;
        halfOwed = midiStepSeen = going = false;
    }

    void setSource (int newSource, int newDivider, bool hasHost) noexcept
    {
        song = newSource == fromSong && hasHost;
        transport.setHostSync (song, stepsPerBeat());
        if (std::exchange (source, newSource) == newSource && std::exchange (divider, newDivider) == newDivider)
            return;
        divider = newDivider;
        pulseCount = 0;
        halfOwed = false;
        songEdge.reset();
        transport.relock();
    }

    // Three steps to a beat instead of four; changed while it follows the song, it takes its place there again.
    void setTriplets (bool on) noexcept { setStepsPerBeat (on ? 3.0 : 4.0); }
    void setStepsPerBeat (double steps) noexcept
    {
        if (std::exchange (beatSteps, steps) == steps)
            return;
        transport.setHostSync (song, stepsPerBeat());
        transport.rejoin();
    }
    double stepsPerBeat() const noexcept { return beatSteps; }

    void setHostTransport (double newPpq, double newBpm, bool playing) noexcept
    {
        transport.setHostTransport (newPpq, newBpm, playing);
        ppq = newPpq;
        bpm = std::max (newBpm, 1.0);
    }
    TransportClock& midi() noexcept { return transport; } // for the MIDI clock's messages
    const TransportClock& midi() const noexcept { return transport; }

    bool followsSong() const noexcept { return song; }

    // START, and whether the song lets it run now. True when it starts with no song to join: the engine goes to its first step.
    bool setRunning (bool on, bool transportNow) noexcept
    {
        const bool started = transportNow && ! transportPlays, was = switchedOn && transportPlays;
        switchedOn = on;
        transportPlays = transportNow;
        if (! (switchedOn && transportPlays) || was)
            return false;
        transport.relock(); // following the song, it joins on the song's step
        joining = true;
        return started && ! song;
    }
    bool pressStart() noexcept { return setRunning (! switchedOn, transportPlays); }
    void setSwitchedOn (bool on) noexcept { switchedOn = on; }
    void stop() noexcept { switchedOn = going = false; }
    bool isSwitchedOn() const noexcept { return switchedOn; }
    bool mayPlay() const noexcept { return transportPlays; }
    bool isRunning() const noexcept { return going; }

    // Once a sample, before next(): whether it runs now.
    bool run() noexcept
    {
        const bool was = std::exchange (going, switchedOn && transportPlays && ! transport.isMidiStopped());
        if (going && ! was && ! std::exchange (joining, false) && song)
            transport.relock();
        return going;
    }
    void rejoin() noexcept { transport.rejoin(); }

    // Moves on one sample; true when a step begins. ownHz: its own clock's steps a second. Its own clock begins a step the
    // moment it is set running.
    bool next (float syncVolts, double ownHz, bool running) noexcept
    {
        const bool begins = step (syncVolts, ownHz, running);
        if (begins)
            sinceStep = 0;
        return begins;
    }

    // After next(): true when the song has started, looped or jumped, with the number of the last step it has played.
    bool takePlace (std::int64_t& lastPulse) noexcept
    {
        lastPulse = placeAt;
        return std::exchange (placed, false);
    }

    double phase() const noexcept { return through; } // of the step, from 0 to 1

    // SYNC OUT at this moment, where so many steps have begun.
    bool syncIsHigh (std::int64_t steps) const noexcept
    {
        const double part = through * pulsesPerStep();
        return divider == perQuarter2 ? (steps & 1) == 0 : part - std::floor (part) < 0.5;
    }

private:
    static constexpr int never = 1 << 30;
    int pulsesPerStep() const noexcept { return divider == perQuarter24 ? (int) std::lround (24.0 / beatSteps) : divider == perQuarter48 ? (int) std::lround (48.0 / beatSteps) : 1; }

    bool step (float syncVolts, double ownHz, bool running) noexcept
    {
        const bool pulse = syncEdge.process (syncVolts);
        const float clock = transport.next();
        sinceStep = std::min (sinceStep + 1, never);
        sincePulse = std::min (sincePulse + 1, never);
        const double songStep = sampleRate * 60.0 / bpm / stepsPerBeat();

        std::int64_t last = 0;
        if (transport.takeTimelineLock (last) && song)
        {
            placed = true;
            placeAt = last;
            songEdge.reset();
            const double at = ppq * stepsPerBeat();
            through = at - std::floor (at);
            stepSamples = songStep;
        }

        const bool midiNow = transport.isMidiClockActive() && (source == fromSong || source == fromMidi);
        midiStepSeen = midiStepSeen && midiNow;
        if (midiNow || song)
        {
            if (! songEdge.process (clock))
                return moveOn();
            if (! midiNow)
                stepSamples = songStep;
            else if (std::exchange (midiStepSeen, true)) // the first has nothing before it to measure from
                stepSamples = std::max (32, sinceStep);
            through = 0.0;
            return true;
        }
        if (source == fromTrigger)
            return pulse ? countPulse() : halfWay();
        if (source == fromMidi)
            return false; // no MIDI clock is coming in

        if (! running)
        {
            through = 1.0;
            return false;
        }
        through += ownHz / sampleRate;
        if (through < 1.0)
            return false;
        through = std::min (through - 1.0, 0.5);
        return true;
    }

    bool moveOn() noexcept
    {
        through = std::min (0.999, through + 1.0 / stepSamples);
        return false;
    }

    bool countPulse() noexcept
    {
        const int slowest = (int) (4.0 * sampleRate);
        const bool twoSteps = divider == perQuarter2;
        pulseSamples = sincePulse < slowest ? sincePulse : 0;
        sincePulse = 0;
        halfOwed = twoSteps && pulseSamples > 0;
        const bool begins = pulseCount == 0;
        pulseCount = (pulseCount + 1) % pulsesPerStep();
        if (! begins)
            return moveOn();
        if (sinceStep < slowest)
            stepSamples = std::max (32.0, halfOwed ? pulseSamples * 0.5 : (double) sinceStep);
        through = 0.0;
        return true;
    }

    // Two steps to a pulse: the second one comes half way to the next.
    bool halfWay() noexcept
    {
        if (! halfOwed || sincePulse < pulseSamples / 2)
            return moveOn();
        halfOwed = false;
        through = 0.0;
        return true;
    }

    TransportClock transport;
    EdgeDetector songEdge, syncEdge;
    int source = fromSong, divider = perStep, sinceStep = 0, sincePulse = never, pulseSamples = 0, pulseCount = 0;
    std::int64_t placeAt = 0;
    double sampleRate = 96000.0, through = 1.0, stepSamples = 12000.0, ppq = 0.0, bpm = 120.0, beatSteps = 4.0;
    bool switchedOn = false, transportPlays = true, going = false;
    bool joining = false; // told already to take its place in the song
    bool song = false, placed = false, halfOwed = false, midiStepSeen = false;
};
} // namespace omega
