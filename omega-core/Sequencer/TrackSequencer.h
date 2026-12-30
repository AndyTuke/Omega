#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <span>

namespace omega
{
// One step of a track: whether it plays, how far off its place, how many times, and how often.
struct TrackStep
{
    bool on = false;
    float shift = 0.0f; // -0.5 to 0.5 of a clock
    int rolls = 1;      // 1 to 8, spread over the step
    int chance = 0;     // see TrackChance

    // Packed into one word, so that a step is never read half changed. An empty one is all zeroes.
    constexpr std::uint32_t packed() const noexcept
    {
        const int s = std::clamp ((int) (shift * 126.0f + (shift < 0.0f ? -0.5f : 0.5f)), -63, 63);
        return (on ? 1u : 0u) | (std::uint32_t) (s & 127) << 1 | (std::uint32_t) (std::clamp (rolls, 1, 8) - 1) << 8 | (std::uint32_t) std::clamp (chance, 0, 63) << 11;
    }
    static constexpr TrackStep unpacked (std::uint32_t w) noexcept
    {
        const int s = (int) (w >> 1 & 127u);
        return { (w & 1u) != 0, (float) (s > 63 ? s - 128 : s) / 126.0f, (int) (w >> 8 & 7u) + 1, (int) (w >> 11 & 63u) };
    }
    constexpr bool operator== (const TrackStep& o) const noexcept { return packed() == o.packed(); }
};

// A step's chance as one number. 0: it always plays. 1 to 20: it is left out so many times 5 percent of the time. From 21: it
// plays on one time round in so many, the first of 2, the second of 2, the first of 3 and so on up to the last of 8.
struct TrackChance
{
    static constexpr int percents = 20, count = 56;
    int skipPercent = 0;       // or, with
    int which = 0, outOf = 0;  // outOf above 0: only on round `which` (from 0) of every `outOf`

    static constexpr TrackChance of (int code) noexcept
    {
        if (code <= percents)
            return { std::max (0, code) * 5 };
        int left = std::min (code, count - 1) - percents - 1;
        for (int m = 2;; ++m)
        {
            if (left < m)
                return { 0, left, m };
            left -= m;
        }
    }
    static constexpr int codeFor (int whichRound, int rounds) noexcept // from 0; of 2 to 8
    {
        int code = percents + 1 + whichRound;
        for (int m = 2; m < rounds; ++m)
            code += m;
        return code;
    }
};

// What a track keeps besides its steps. The last three are 0 to 16: how strongly.
enum TrackSetting { trackLength, trackDivision, trackHuman, trackSwing, trackQuantize, numTrackSettings };

// Sequences of tracks that each go round by themselves: every track has a length and a clock division of its own, and every step
// a shift, a roll and a chance. The one being played and edited is a copy (`working`); the rest are kept until loaded, or
// played in a row as a song. Where a track is follows from the count of the clock alone, so a host's jump lands on the
// same step as playing there would. Any thread may read and write it at any time; TrackPlayer plays it.
template <int NumTracks, int NumSaved = 64>
class TrackSequencer
{
public:
    static constexpr int numTracks = NumTracks, numSaved = NumSaved, maxSteps = 64;
    static constexpr int working = NumSaved, spare = NumSaved + 1, numSlots = NumSaved + 2; // spare: a fill, written before it plays

    struct Pattern // plain data, for presets and saved states
    {
        std::array<std::array<TrackStep, maxSteps>, NumTracks> steps {};
        std::array<std::array<int, numTrackSettings>, NumTracks> settings {};
        constexpr Pattern() noexcept { for (auto& s : settings) s = { 16, 1, 0, 0, 0 }; }
        constexpr bool operator== (const Pattern&) const noexcept = default;
    };

    TrackSequencer() noexcept
    {
        for (int s = 0; s < numSlots; ++s)
            clear (s);
    }

    TrackStep step (int slot, int track, int i) const noexcept { return TrackStep::unpacked (at (slot, track).steps[(std::size_t) i].load (relaxed)); }
    void setStep (int slot, int track, int i, const TrackStep& s) noexcept { at (slot, track).steps[(std::size_t) i].store (s.packed(), relaxed); }
    int setting (int slot, int track, TrackSetting which) const noexcept { return at (slot, track).settings[(std::size_t) which].load (relaxed); }
    void setSetting (int slot, int track, TrackSetting which, int value) noexcept
    {
        const int least = which <= trackDivision ? 1 : 0, most = which == trackLength ? maxSteps : 16;
        at (slot, track).settings[(std::size_t) which].store (std::clamp (value, least, most), relaxed);
    }

    void copyTrack (int fromSlot, int fromTrack, int toSlot, int toTrack) noexcept
    {
        const auto& from = at (fromSlot, fromTrack);
        auto& to = at (toSlot, toTrack);
        for (std::size_t i = 0; i < maxSteps; ++i)
            to.steps[i].store (from.steps[i].load (relaxed), relaxed);
        for (std::size_t i = 0; i < numTrackSettings; ++i)
            to.settings[i].store (from.settings[i].load (relaxed), relaxed);
    }
    void copy (int from, int to) noexcept
    {
        for (int t = 0; t < NumTracks; ++t)
            copyTrack (from, t, to, t);
    }
    void clearSteps (int slot, int track) noexcept
    {
        for (auto& s : at (slot, track).steps)
            s.store (0, relaxed);
    }
    void clear (int slot) noexcept { set (slot, {}); }
    bool isUsed (int slot) const noexcept
    {
        for (int t = 0; t < NumTracks; ++t)
            for (const auto& s : at (slot, t).steps)
                if ((s.load (relaxed) & 1u) != 0)
                    return true;
        return false;
    }

    Pattern get (int slot) const noexcept
    {
        Pattern out;
        for (int t = 0; t < NumTracks; ++t)
        {
            for (int i = 0; i < maxSteps; ++i)
                out.steps[(std::size_t) t][(std::size_t) i] = step (slot, t, i);
            for (int i = 0; i < numTrackSettings; ++i)
                out.settings[(std::size_t) t][(std::size_t) i] = setting (slot, t, (TrackSetting) i);
        }
        return out;
    }
    void set (int slot, const Pattern& s) noexcept
    {
        for (int t = 0; t < NumTracks; ++t)
        {
            for (int i = 0; i < maxSteps; ++i)
                setStep (slot, t, i, s.steps[(std::size_t) t][(std::size_t) i]);
            for (int i = 0; i < numTrackSettings; ++i)
                setSetting (slot, t, (TrackSetting) i, s.settings[(std::size_t) t][(std::size_t) i]);
        }
    }

    // ---- Where a track is after so many clocks
    struct Place
    {
        int step = 0;
        std::int64_t round = 0;  // how often it has been round before
        bool starts = false;     // on this very clock
    };
    Place placeOf (int slot, int track, std::int64_t clock) const noexcept
    {
        const int length = setting (slot, track, trackLength), division = setting (slot, track, trackDivision);
        const std::int64_t steps = floorDivide (clock, division), round = floorDivide (steps, length);
        return { (int) (steps - round * length), round, steps * division == clock };
    }
    // The clocks its longest track takes: when that is back at its first step, the sequence is.
    int clocksRound (int slot) const noexcept
    {
        int longest = 1;
        for (int t = 0; t < NumTracks; ++t)
            longest = std::max (longest, setting (slot, t, trackLength) * setting (slot, t, trackDivision));
        return longest;
    }

private:
    static constexpr auto relaxed = std::memory_order_relaxed;
    static constexpr std::int64_t floorDivide (std::int64_t a, std::int64_t b) noexcept { return a >= 0 ? a / b : -((b - 1 - a) / b); }
    struct Track
    {
        std::array<std::atomic<std::uint32_t>, maxSteps> steps {};
        std::array<std::atomic<int>, numTrackSettings> settings {};
    };
    Track& at (int slot, int track) noexcept { return tracks[(std::size_t) (slot * NumTracks + track)]; }
    const Track& at (int slot, int track) const noexcept { return tracks[(std::size_t) (slot * NumTracks + track)]; }
    std::array<Track, (std::size_t) (numSlots * NumTracks)> tracks {};
};
} // namespace omega
