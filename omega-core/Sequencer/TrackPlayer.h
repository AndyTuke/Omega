#pragma once

#include <Modulation/EdgeDetector.h>
#include <Sequencer/TrackSequencer.h>
#include <Sequencer/TransportClock.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <span>

namespace omega
{
// Plays a TrackSequencer in time: PLAY, the host's timeline, MIDI clock, a clock jack or its own tempo. A step may sound up to
// half a clock before its place, so each clock looks one ahead. What is left to luck is worked out from the count of the
// clock, so a song plays the same every time it is written to a file. Audio thread only, but for what says otherwise.
template <int NumTracks, int NumSaved = 64>
class TrackPlayer
{
public:
    using Sequencer = TrackSequencer<NumTracks, NumSaved>;
    static constexpr int maxSongParts = 64, clocksPerQuarter = 4;

    struct Settings
    {
        bool run = true, hostSync = true;
        bool droppedOut = false;          // silent while it counts on; heard again from the sequence's first step
        std::uint32_t rolled = 0;         // tracks that roll as long as this lasts, whatever their steps say
        int liveRolls = 2;
        std::uint32_t doubted = 0;        // tracks that miss some of their steps as long as this lasts
        int liveChance = 10;              // see TrackChance
    };

    Sequencer& sequences() noexcept { return tracks; }
    const Sequencer& sequences() const noexcept { return tracks; }
    TransportClock& transport() noexcept { return clock; }

    // ---- Any thread
    // Loads a saved sequence: when the one playing comes round, or at once while stopped.
    void load (int slot) noexcept { wanted.store (slot, std::memory_order_release); }
    // Plays, or with keep takes over, what is in the spare slot for these tracks, from when the sequence next comes round.
    void fill (std::uint32_t trackBits, bool keep) noexcept { fillWanted.store (trackBits | (keep ? keepBit : 0u), std::memory_order_release); }
    // Saved sequences one after another instead of the working one; empty: no song. Without loop it falls silent after the last.
    void setSong (std::span<const std::int8_t> order, bool loop) noexcept
    {
        const auto n = std::min (order.size(), (std::size_t) maxSongParts);
        for (std::size_t i = 0; i < n; ++i)
            song[i].store (std::clamp ((int) order[i], 0, NumSaved - 1), std::memory_order_relaxed);
        songLoops.store (loop, std::memory_order_relaxed);
        songParts.store ((int) n, std::memory_order_release);
    }
    bool hasSong() const noexcept { return songParts.load (std::memory_order_acquire) > 0; }

    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        clock.prepare (sampleRate);
        clockEdge.reset();
        clockSamples = (int) (0.12 * sampleRate);
        running = false;
        count = -1;
        origin = 0;
        isMeasured = isSilent = false;
        forget();
    }

    void setSettings (const Settings& s) noexcept // once a block
    {
        settings = s;
        isSilent = isSilent || settings.droppedOut;
        clock.setHostSync (settings.hostSync, (double) clocksPerQuarter);
    }
    void setHostTransport (double ppq, double bpm, bool playing) noexcept
    {
        hostBpm = bpm;
        clock.setHostTransport (ppq, bpm, playing);
    }
    void dropIn() noexcept { isSilent = false; } // now, without waiting for the first step
    void midiStart() noexcept { clock.midiStart(); restart(); }
    void restart() noexcept // the next clock plays every track's first step
    {
        origin = count + 1;
        fillEnd = 0;
        forget();
    }

    // One sample: a bit for each track that is struck now.
    std::uint32_t next (double bpm, bool external, float clockVolts) noexcept
    {
        const bool followsHost = settings.hostSync && ! external;
        const bool shouldRun = settings.run && ! clock.isMidiStopped();
        if (shouldRun && ! running && ! followsHost)
        {
            count = -1;
            restart();
            clock.restartInternal(); // PLAY plays the first step at once
            clockEdge.reset();
        }
        if (! shouldRun && running)
            forget();
        running = shouldRun;
        if (! running)
            takeWhileStopped();

        clock.setInternalRateHz (bpm / 60.0 * clocksPerQuarter);
        const float generated = clock.next(), volts = external ? clockVolts : generated;
        std::int64_t last = 0;
        if (clock.takeTimelineLock (last) && ! external)
        {
            count = last;
            origin = 0;
            fillEnd = 0;
            clockEdge.reset(); // a clock already high at the new place still counts as this one
            forget();
        }

        since = std::min (since + 1, 1 << 28);
        clocked = clockEdge.process (volts) && (running || followsHost); // the song goes on counting while stopped
        cameRound = false;
        std::uint32_t struck = 0;
        if (clocked)
            beginClock (external || clock.isMidiClockActive() ? 0.0 : settings.hostSync ? hostBpm : bpm);
        if (! running)
        {
            if (clocked)
                timers.fill ({});
            return 0;
        }
        for (int t = 0; t < NumTracks; ++t)
        {
            auto& k = timers[(std::size_t) t];
            bool now = false;
            for (auto* coming : { &k.due, &k.ahead })
                if (coming->in > 0 && --coming->in == 0)
                {
                    now = true;
                    k.rollsLeft = coming->rolls - 1;
                    k.rollEvery = k.rollIn = std::max (1, coming->length / coming->rolls);
                }
            if (! now && k.rollsLeft > 0 && --k.rollIn == 0)
            {
                now = true;
                --k.rollsLeft;
                k.rollIn = k.rollEvery;
            }
            struck |= now ? 1u << t : 0u;
        }
        return isSilent ? 0u : struck;
    }

    // A drum played by hand while it runs: the step it belongs to and how far off that it was. That step does not sound again
    // this time round. False while stopped, or in a song.
    bool stepForHit (int track, int& step, float& shift) noexcept
    {
        if (! running || count < 0 || hasSong())
            return false;
        const float into = std::clamp ((float) since / (float) clockSamples, 0.0f, 1.0f);
        const std::int64_t here = count - origin, nearest = into < 0.5f ? here : here + 1;
        const int division = tracks.setting (Sequencer::working, track, trackDivision);
        const std::int64_t start = (nearest + division / 2) / division * division; // of the track's own steps
        step = tracks.placeOf (Sequencer::working, track, start).step;
        shift = std::clamp ((float) (here - start) + into, -0.5f, 0.5f);
        auto& k = timers[(std::size_t) track];
        if (start > here)
            k.skip = origin + start;
        k.due.in = k.ahead.in = k.rollsLeft = 0;
        return true;
    }

    bool isRunning() const noexcept { return running; }
    bool isDroppedOut() const noexcept { return isSilent; }
    bool startsClock() const noexcept { return clocked && running; } // on this sample
    bool startsRound() const noexcept { return cameRound && running; }
    // Where a track is in what it plays; -1 while stopped.
    int playingStep (int track) const noexcept { return running && count >= 0 && slotNow >= 0 ? tracks.placeOf (slotNow, track, count - partStart).step : -1; }
    bool startsStep (int track) const noexcept { return running && count >= 0 && slotNow >= 0 && tracks.placeOf (slotNow, track, count - partStart).starts; } // on the clock last heard
    int playingSongPart() const noexcept { return running && hasSong() ? partNow : -1; }

private:
    static constexpr std::uint32_t keepBit = 1u << 31;
    static constexpr double longestClock = 2.0; // seconds
    struct Coming { int in = 0, rolls = 1, length = 1; }; // in samples
    struct Timers
    {
        Coming due, ahead; // this clock's step; the next one's, if it is early
        std::int64_t playedAhead = -1, skip = -1; // clocks whose step has sounded, or been played by hand
        int rollsLeft = 0, rollEvery = 1, rollIn = 0;
    };

    void forget() noexcept { timers.fill ({}); since = 0; isFirstClock = true; }

    // A number from 0 to 1 that depends only on the clock, the track and what it is for.
    static float luck (std::int64_t c, int track, std::uint32_t purpose) noexcept
    {
        std::uint64_t x = (std::uint64_t) c * 0x9E3779B97F4A7C15ull + (std::uint64_t) (track + 1) * 0xBF58476D1CE4E5B9ull + purpose * 0x94D049BB133111EBull;
        x ^= x >> 30; x *= 0xBF58476D1CE4E5B9ull;
        x ^= x >> 27; x *= 0x94D049BB133111EBull;
        x ^= x >> 31;
        return (float) (x >> 40) / 16777216.0f;
    }

    // What plays on a clock: which slot, and the clock that slot began on.
    struct Playing { int slot = Sequencer::working; std::int64_t start = 0; int part = 0; };
    Playing playingOn (std::int64_t c) const noexcept
    {
        const int parts = songParts.load (std::memory_order_acquire);
        if (parts == 0)
            return { Sequencer::working, origin, 0 };
        const auto slotOf = [this] (int i) { return song[(std::size_t) i].load (std::memory_order_relaxed); };
        std::int64_t whole = 0;
        for (int i = 0; i < parts; ++i)
            whole += tracks.clocksRound (slotOf (i));
        std::int64_t into = c - origin;
        if (into >= whole && ! songLoops.load (std::memory_order_relaxed))
            return { -1, c, parts - 1 };
        into = ((into % whole) + whole) % whole;
        std::int64_t start = c - into;
        for (int i = 0;; ++i)
        {
            const int clocks = tracks.clocksRound (slotOf (i));
            if (into < clocks || i == parts - 1)
                return { slotOf (i), start, i };
            into -= clocks;
            start += clocks;
        }
    }
    int slotOfTrack (const Playing& p, int track, std::int64_t c) const noexcept
    {
        return p.slot == Sequencer::working && c < fillEnd && (fillTracks >> track & 1u) != 0 ? Sequencer::spare : p.slot;
    }

    void takeWhileStopped() noexcept
    {
        if (wanted.load (std::memory_order_relaxed) >= 0)
            tracks.copy (wanted.exchange (-1, std::memory_order_acquire), Sequencer::working);
        if (fillWanted.load (std::memory_order_relaxed) != 0)
            keepFill (fillWanted.exchange (0, std::memory_order_acquire));
        isSilent = settings.droppedOut;
    }
    void keepFill (std::uint32_t which) noexcept
    {
        for (int t = 0; t < NumTracks; ++t)
            if ((which >> t & 1u) != 0)
                for (int i = 0; i < Sequencer::maxSteps; ++i)
                    tracks.setStep (Sequencer::working, t, i, tracks.step (Sequencer::spare, t, i));
    }

    // The sequence is back at its first step: what has been waiting for that happens.
    void comeRound() noexcept
    {
        if (const int slot = wanted.exchange (-1, std::memory_order_acquire); slot >= 0)
        {
            tracks.copy (slot, Sequencer::working);
            origin = count;
        }
        if (const auto f = fillWanted.exchange (0, std::memory_order_acquire); f != 0)
        {
            if ((f & keepBit) != 0)
                keepFill (f);
            else
            {
                fillTracks = f;
                fillEnd = count + tracks.clocksRound (Sequencer::working);
            }
        }
        if (! settings.droppedOut)
            isSilent = false;
    }

    void beginClock (double knownBpm) noexcept
    {
        ++count;
        // How long a clock lasts: known from a tempo, or as long as the last one did; the first after a stop measures nothing.
        if (knownBpm > 0.0)
            clockSamples = (int) (sampleRate * 60.0 / (knownBpm * clocksPerQuarter));
        else if (! isFirstClock && since < (int) (longestClock * sampleRate))
        {
            clockSamples = since;
            isMeasured = true;
        }
        clockSamples = std::clamp (clockSamples, 16, (int) (longestClock * sampleRate));
        isFirstClock = false;
        since = 0;

        auto now = playingOn (count);
        if (now.slot >= 0 && (count - now.start) % tracks.clocksRound (now.slot) == 0)
        {
            cameRound = true;
            comeRound();
            now = playingOn (count);
        }
        slotNow = now.slot;
        partStart = now.start;
        partNow = now.part;

        const auto after = playingOn (count + 1);
        const bool changes = wanted.load (std::memory_order_relaxed) >= 0 && now.slot == Sequencer::working && (count + 1 - now.start) % tracks.clocksRound (now.slot) == 0;
        for (int t = 0; t < NumTracks; ++t)
        {
            auto& k = timers[(std::size_t) t];
            if (k.ahead.in > 0) // the clock came sooner than the last one promised
                k.due = { 1, k.ahead.rolls, k.ahead.length };
            else if (const auto due = coming (now, t, count); due.rolls > 0 && k.playedAhead != count && k.skip != count)
                k.due = { std::max (1, due.in), due.rolls, due.length };
            // The next clock's step may come before it.
            k.ahead.in = 0;
            if (const auto early = changes ? Coming { 0, 0, 1 } : coming (after, t, count + 1); early.rolls > 0 && early.in < 0 && (knownBpm > 0.0 || isMeasured) && k.skip != count + 1)
            {
                k.ahead = { std::max (1, clockSamples + early.in), early.rolls, early.length };
                k.playedAhead = count + 1;
            }
        }
    }

    // A track's step on a clock: when it sounds, in samples after the clock, or before it if below 0. No rolls: nothing does.
    Coming coming (const Playing& p, int track, std::int64_t c) const noexcept
    {
        constexpr Coming nothing { 0, 0, 1 };
        if (p.slot < 0 || c < p.start)
            return nothing;
        const int slot = slotOfTrack (p, track, c);
        const auto place = tracks.placeOf (slot, track, c - p.start);
        if (! place.starts)
            return nothing;
        auto step = tracks.step (slot, track, place.step);
        if ((settings.rolled >> track & 1u) != 0)
            step = { true, 0.0f, settings.liveRolls, 0 };
        if (! step.on || ! passes (step.chance, place.round, c, track, 1))
            return nothing;
        if ((settings.doubted >> track & 1u) != 0 && ! passes (settings.liveChance, place.round, c, track, 2))
            return nothing;
        const auto strength = [&] (TrackSetting s) { return (float) tracks.setting (slot, track, s) / 16.0f; };
        const float human = strength (trackHuman) * (luck (c, track, 3) - 0.5f);
        const float shift = std::clamp (step.shift * (1.0f - strength (trackQuantize)) + human, -0.5f, 0.5f);
        const int length = clockSamples * tracks.setting (slot, track, trackDivision);
        const float swing = place.step % 2 == 1 ? 0.5f * strength (trackSwing) * (float) length : 0.0f;
        return { (int) std::min (shift * (float) clockSamples + swing, (float) length - 2.0f), step.rolls, length };
    }
    static bool passes (int chance, std::int64_t round, std::int64_t c, int track, std::uint32_t purpose) noexcept
    {
        const auto t = TrackChance::of (chance);
        return t.outOf > 0 ? round % t.outOf == t.which : 100.0f * luck (c, track, purpose) >= (float) t.skipPercent;
    }

    Sequencer tracks;
    std::array<std::atomic<int>, maxSongParts> song {};
    std::atomic<int> songParts { 0 }, wanted { -1 };
    std::atomic<bool> songLoops { true };
    std::atomic<std::uint32_t> fillWanted { 0 };

    Settings settings;
    TransportClock clock;
    EdgeDetector clockEdge;
    double sampleRate = 96000.0, hostBpm = 120.0;
    std::array<Timers, (std::size_t) NumTracks> timers {};
    std::int64_t count = -1, origin = 0, partStart = 0, fillEnd = 0; // in clocks
    std::uint32_t fillTracks = 0;
    int clockSamples = 12000, since = 0, slotNow = Sequencer::working, partNow = 0;
    bool running = false, isFirstClock = true, isMeasured = false, isSilent = false, clocked = false, cameRound = false;
};
} // namespace omega
