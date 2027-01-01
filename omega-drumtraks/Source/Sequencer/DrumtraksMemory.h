#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <iterator>

namespace omega::drumtraks
{
enum Drum { bass, snare, rim, tom1, tom2, crash, ride, closedHat, openHat, claps, tambourine, cowbell, cabasa, numDrums };

inline constexpr int ticksPerBeat = 24, ticksPerWhole = 96; // a beat here is a quarter note, what the tempo counts
inline constexpr int numPatterns = 99, numSongs = 99, alwaysEmpty = 99; // 00 to 98; 99 is nothing, for stopping
inline constexpr int maxSteps = 99, topSetting = 15;

// The note values that can be chosen, as what they divide a whole note into.
inline constexpr int beatValues[] = { 2, 4, 6, 8, 12, 16, 24, 32 }, numBeatValues = 8;
inline constexpr int corrections[] = { 2, 4, 6, 8, 12, 16, 24, 32, 48, 96 }, numCorrections = 10;
inline constexpr int swings[] = { 50, 54, 58, 62, 66, 70 }, numSwings = 6; // the off-beat 12 to 17 ticks into its beat

// The tempos SLOWER and FASTER go through, and the steps a song changes its tempo by.
inline constexpr int tempos[] = {
    40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79,
    80, 81, 82, 83, 84, 86, 87, 89, 91, 92, 94, 95, 97, 98, 100, 102, 103, 105, 107, 109, 111, 113, 115, 118, 120, 122, 125, 128, 130, 133, 136, 139, 143, 146,
    150, 154, 158, 162, 167, 171, 176, 182, 187, 193, 200, 207, 214, 222, 231, 240, 250 };
inline constexpr int numTempos = (int) std::size (tempos);
constexpr int nearestTempo (double bpm) noexcept
{
    int best = 0;
    for (int i = 1; i < numTempos; ++i)
        if (std::max (tempos[i] - bpm, bpm - tempos[i]) < std::max (tempos[best] - bpm, bpm - tempos[best]))
            best = i;
    return best;
}

// One hit: when, and which drum. One that was programmed brings its own volume and tuning, the others take the knobs'.
struct Hit
{
    std::uint32_t tick = 0;
    std::uint8_t drum = 0, flags = 0, volume = 0, tuning = 0; // volume and tuning 0 to 15
    enum Flag : std::uint8_t { accented = 1, programmed = 2 };
    bool is (Flag f) const noexcept { return (flags & f) != 0; }
    int bytes() const noexcept { return is (programmed) ? 3 : 2; } // of the original's memory
};

struct Pattern
{
    std::uint32_t ticks = ticksPerWhole;
    std::uint16_t count = 0, programmed = 0; // programmed: bit d: what is recorded for drum d keeps the knobs as they stand
    std::uint8_t beats = 4, beatValue = 1, measures = 1, correction = 5, swing = 0; // beatValue, correction and swing are places in the tables above
    int ticksPerMark() const noexcept { return ticksPerWhole / beatValues[beatValue]; } // of its time signature: the metronome's
    int correctionTicks() const noexcept { return ticksPerWhole / corrections[correction]; }
    bool canSwing() const noexcept { return beatValues[beatValue] == 4; }
    void measure() noexcept { ticks = (std::uint32_t) (beats * ticksPerMark() * measures); }
};

// One step of a song, in a byte as the original keeps it: a pattern, a change of volume or tempo by up to 15, or nothing yet.
struct Step
{
    enum class Kind { pattern, volume, tempo, blank };
    std::uint8_t byte = 0xe0;

    static constexpr Step ofPattern (int number) noexcept { return { (std::uint8_t) (number & 127) }; }
    static constexpr Step ofChange (Kind k, int by) noexcept { return { (std::uint8_t) ((k == Kind::volume ? 0x80 : 0xa0) | (by & 31)) }; }
    constexpr Kind kind() const noexcept { return byte < 0x80 ? Kind::pattern : byte < 0xa0 ? Kind::volume : byte < 0xc0 ? Kind::tempo : Kind::blank; }
    constexpr int pattern() const noexcept { return byte & 127; }
    constexpr int change() const noexcept { return (byte & 31) > 15 ? (byte & 31) - 32 : byte & 31; }
};

struct Song
{
    std::uint8_t count = 0, initialTempo = 0; // initialTempo: one more than its place in the table; 0: none
    std::array<Step, maxSteps> steps {};
};

// Everything the Drumtraks remembers, saved as it is: the hits of all patterns one after another, as much as the original had
// room for, and the songs.
struct Memory
{
    static constexpr int capacity = 3289, bytesInAll = 2 * capacity;

    std::uint32_t version = 1;
    std::uint8_t pattern = 0, song = 0, playsSong = 0, spare = 0;
    std::array<Pattern, numPatterns> patterns {};
    std::array<Song, numSongs> songs {};
    std::array<Hit, capacity> hits {};

    // For reading: 99 is there too, and empty.
    const Pattern& patternAt (int p) const noexcept
    {
        static constexpr Pattern nothing {};
        return p >= 0 && p < numPatterns ? patterns[(size_t) p] : nothing;
    }
    const Song& songAt (int s) const noexcept
    {
        static constexpr Song nothing {};
        return s >= 0 && s < numSongs ? songs[(size_t) s] : nothing;
    }
    bool isEmpty (int p) const noexcept { return patternAt (p).count == 0; }
    bool isEmptySong (int s) const noexcept { return songAt (s).count == 0; }
    int firstHit (int p) const noexcept
    {
        int at = 0;
        for (int i = 0; i < p; ++i)
            at += patterns[(size_t) i].count;
        return at;
    }
    int numHits() const noexcept { return firstHit (numPatterns); }
    int bytesUsed() const noexcept
    {
        int used = 0;
        for (int i = 0, n = numHits(); i < n; ++i)
            used += hits[(size_t) i].bytes();
        for (const auto& s : songs)
            used += s.count;
        return used;
    }
    int percentLeft() const noexcept { return std::clamp ((bytesInAll - bytesUsed()) * 100 / bytesInAll, 0, 99); }
    bool isFull() const noexcept { return bytesInAll - bytesUsed() < 3; }

    // Writes a hit in its place, over one of the same drum at the same time. False when there is no room.
    bool write (int p, const Hit& h) noexcept
    {
        auto& pattern_ = patterns[(size_t) p];
        const int first = firstHit (p), end = first + pattern_.count;
        int at = first;
        while (at < end && hits[(size_t) at].tick < h.tick)
            ++at;
        for (; at < end && hits[(size_t) at].tick == h.tick; ++at) // behind the others there: the last one on a channel is heard
            if (hits[(size_t) at].drum == h.drum)
            {
                hits[(size_t) at] = h;
                return true;
            }
        if (isFull() || numHits() >= capacity)
            return false;
        const auto from = hits.begin() + at, last = hits.begin() + numHits();
        std::copy_backward (from, last, last + 1);
        hits[(size_t) at] = h;
        ++pattern_.count;
        return true;
    }

    // Takes hits out of a pattern: those which() says yes to.
    template <typename Which>
    bool remove (int p, Which&& which) noexcept
    {
        const int first = firstHit (p), last = numHits();
        const auto begin = hits.begin() + first, end = begin + patterns[(size_t) p].count;
        const auto kept = std::remove_if (begin, end, which);
        const auto gone = end - kept;
        if (gone == 0)
            return false;
        std::copy (end, hits.begin() + last, kept);
        patterns[(size_t) p].count = (std::uint16_t) (patterns[(size_t) p].count - gone);
        return true;
    }
    void erase (int p) noexcept
    {
        remove (p, [] (const Hit&) { return true; });
        patterns[(size_t) p] = {};
    }

    // Puts a pattern behind another, or into an empty one as it is. A pattern can go behind itself.
    bool append (int from, int to) noexcept
    {
        if (isEmpty (from) || to >= numPatterns)
            return false;
        const auto source = patterns[(size_t) from];
        const int added = source.count;
        int bytes = 0;
        for (int i = 0, first = firstHit (from); i < added; ++i)
            bytes += hits[(size_t) (first + i)].bytes();
        if (bytesUsed() + bytes > bytesInAll || numHits() + added > capacity)
            return false;
        auto& target = patterns[(size_t) to];
        const bool copies = target.count == 0;
        const std::uint32_t behind = copies ? 0 : target.ticks;
        const auto at = hits.begin() + firstHit (to) + target.count, last = hits.begin() + numHits();
        std::copy_backward (at, last, last + added);
        int first = firstHit (from);
        if (from > to)
            first += added; // the source moved up with the rest
        for (int i = 0; i < added; ++i)
        {
            auto h = hits[(size_t) (first + i)];
            h.tick += behind;
            at[i] = h;
        }
        if (copies)
            target = source;
        else
        {
            target.count = (std::uint16_t) (target.count + added);
            target.ticks += source.ticks;
            target.measures = (std::uint8_t) std::min (99, target.measures + source.measures);
        }
        return true;
    }
    bool appendSong (int from, int to) noexcept
    {
        if (isEmptySong (from) || to >= numSongs)
            return false;
        const auto source = songs[(size_t) from];
        auto& target = songs[(size_t) to];
        if (target.count + source.count > maxSteps || bytesUsed() + source.count > bytesInAll)
            return false;
        if (target.count == 0)
            target.initialTempo = source.initialTempo;
        std::copy_n (source.steps.begin(), source.count, target.steps.begin() + target.count);
        target.count = (std::uint8_t) (target.count + source.count);
        return true;
    }

    // Something read from a file: put right what could not have been written here.
    bool repair() noexcept
    {
        int all = 0;
        for (const auto& p : patterns)
            all += p.count;
        if (version != 1 || all > capacity)
            return false;
        pattern = std::min<std::uint8_t> (pattern, alwaysEmpty);
        song = std::min<std::uint8_t> (song, alwaysEmpty);
        playsSong = playsSong != 0 ? 1 : 0;
        int at = 0;
        for (auto& p : patterns)
        {
            p.beats = (std::uint8_t) std::clamp<int> (p.beats, 1, 99);
            p.beatValue = std::min<std::uint8_t> (p.beatValue, numBeatValues - 1);
            p.measures = (std::uint8_t) std::clamp<int> (p.measures, 1, 99);
            p.correction = std::min<std::uint8_t> (p.correction, numCorrections - 1);
            p.swing = std::min<std::uint8_t> (p.swing, numSwings - 1);
            p.programmed &= (1 << numDrums) - 1;
            if (p.ticks < 1 || p.ticks > 10000000u)
                p.measure();
            const auto begin = hits.begin() + at, end = begin + p.count;
            for (auto h = begin; h != end; ++h)
            {
                h->tick = std::min (h->tick, p.ticks - 1);
                h->drum = std::min<std::uint8_t> (h->drum, numDrums - 1);
                h->volume = std::min<std::uint8_t> (h->volume, topSetting);
                h->tuning = std::min<std::uint8_t> (h->tuning, topSetting);
                h->flags &= 3;
            }
            std::stable_sort (begin, end, [] (const Hit& a, const Hit& b) { return a.tick < b.tick; });
            at += p.count;
        }
        for (auto& s : songs)
        {
            s.count = std::min<std::uint8_t> (s.count, maxSteps);
            s.initialTempo = std::min<std::uint8_t> (s.initialTempo, numTempos);
            for (auto& e : s.steps)
                if (e.kind() == Step::Kind::pattern)
                    e.byte = std::min<std::uint8_t> (e.byte, alwaysEmpty);
        }
        return true;
    }
};
} // namespace omega::drumtraks
