#pragma once

#include <cmath>
#include <cstdint>

namespace omega
{
// Keeps a host-synced sequencer on the step the host's timeline implies, as if it had been running
// since the start of the song: step = pulse number mod pattern length, pulse 0 at position 0.
// The host clock's pulses are already locked to the timeline (HostClock), but a sequencer counts
// them from wherever it happened to be; so whenever the transport starts, loops or jumps, or the
// pulse rate changes, this works out which pulse the timeline is on and the engine re-places its
// play head from that. During continuous play nothing is done, so normal stepping is untouched.
class TimelineLock
{
public:
    // Call once per block with the host's position and tempo at the block start. expectedPpq is
    // where the engine's own sample-by-sample count says the host should be; a gap between the two
    // is a jump. locked = the sequencer's clock really comes from the host (host sync on, no MIDI
    // clock).
    void observe (double ppq, double bpm, bool playing, bool locked, double pulsesPerQuarter, double expectedPpq) noexcept
    {
        if (! std::isfinite (ppq) || ! std::isfinite (expectedPpq) || ! std::isfinite (bpm))
            return; // a host never sends this; the cast below would be undefined
        const bool active = locked && playing;
        // The engine counted the last block at that block's starting tempo. A tempo change inside it
        // (a step or a ramp in the host's automation) leaves the count short or long by at most the
        // tempo change, as a share of the old tempo, times the distance counted: allowed for, so a
        // tempo change is never taken for a jump (which would fire a step a second time).
        const double counted = std::abs (expectedPpq - lastPpq);
        const double tempoSlack = lastBpm > 0.0 ? std::abs (bpm - lastBpm) / lastBpm * counted : 0.0;
        const bool jumped = std::abs (ppq - expectedPpq) > jumpToleranceQuarters + tempoSlack;
        const double place = ppq * pulsesPerQuarter;
        const bool betweenPulses = place - std::floor (place) >= 0.5;
        if (active && (! wasActive || jumped || pulsesPerQuarter != lastRate || (rejoining && betweenPulses)))
        {
            rejoining = false;
            // The clock is high for the first half of each pulse. Landing in that half means the
            // pulse is still to be played (the engine re-arms its edge detector, so it fires now);
            // landing in the low half means this pulse has played and the next one is coming.
            last = (std::int64_t) std::floor (place) - (betweenPulses ? 0 : 1);
            pending = true;
        }
        wasActive = active;
        lastRate = pulsesPerQuarter;
        lastPpq = ppq;
        lastBpm = bpm;
    }

    // True once after a re-lock, with the number of the last pulse already played (-1 = none yet;
    // the next pulse is lastPulse + 1).
    bool take (std::int64_t& lastPulse) noexcept
    {
        if (! pending)
            return false;
        pending = false;
        lastPulse = last;
        return true;
    }

    // A sequencer switched on in the middle of the song: the next observe() places it, as at a transport start.
    void relock() noexcept { wasActive = false; }

    // Its contents were replaced while it plays (a preset): placed again once the pulse now sounding is over, so that
    // no step is played twice.
    void rejoin() noexcept { rejoining = true; }

    void reset() noexcept { pending = rejoining = wasActive = false; }

    // The pattern position of a pulse number, for any sign.
    static int wrap (std::int64_t pulse, int length) noexcept
    {
        if (length <= 0)
            return 0;
        const auto r = (int) (pulse % length);
        return r < 0 ? r + length : r;
    }

private:
    // Rounding in the engine's own count, with the tempo steady; a hundredth of a quarter note is
    // well above it and well below any jump a user makes.
    static constexpr double jumpToleranceQuarters = 0.01;

    std::int64_t last = -1;
    double lastRate = 0.0, lastPpq = 0.0, lastBpm = 0.0;
    bool pending = false, wasActive = false, rejoining = false;
};
} // namespace omega
