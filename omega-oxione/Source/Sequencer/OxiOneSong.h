#pragma once

#include "Sequencer/OxiOnePattern.h"

#include <array>
#include <cstdint>
#include <memory>

namespace omega::oxione
{
// A place in a song: which saved pattern a sequencer plays, how often, and where it goes from there.
struct SongSlot
{
    enum Next { next, previous, first, random, other, numNexts };
    static constexpr int empty = 0, blank = numSlots + 1, mostRepeats = 19; // a blank one is a bar of silence
    int pattern = empty, repeats = 1;                                       // from 1; repeats 0: until another is chosen
    int then = next, program = 0, bank = 0;                                 // the last two from 1; 0: none is sent

    bool isThere() const noexcept { return pattern != empty; }
    bool operator== (const SongSlot&) const = default;
};
inline constexpr const char* nextNames[SongSlot::numNexts] = { "Next", "Prev", "First", "Rand", "Other" };
inline constexpr int numSongs = 4, songColumns = 64;

struct Song
{
    using Lane = std::array<SongSlot, songColumns>; // of one sequencer
    std::array<Lane, numSequencers> lanes;
    int master = 0; // from 1, the lane that leads all the others; 0: each goes its own way

    bool isEmpty() const noexcept
    {
        for (const auto& l : lanes)
            if (firstOf (l) >= 0)
                return false;
        return true;
    }
    static int firstOf (const Lane& l) noexcept { return stepped (l, -1, 1); }
    // The next slot there is, one way or the other, round the ends; -1: there is none.
    static int stepped (const Lane& l, int from, int by) noexcept
    {
        for (int i = 1; i <= songColumns; ++i)
            if (const int at = ((from + by * i) % songColumns + songColumns) % songColumns; l[(size_t) at].isThere())
                return at;
        return -1;
    }
    // Where a lane goes after a slot; the same each time at the same place in the song.
    static int after (const Lane& l, int slot, std::int64_t count, int luckOf) noexcept
    {
        const int then = l[(size_t) slot].then;
        if (then == SongSlot::previous) return stepped (l, slot, -1);
        if (then == SongSlot::first)    return firstOf (l);
        if (then == SongSlot::random || then == SongSlot::other)
        {
            int there = 0;
            for (int i = 0; i < songColumns; ++i)
                there += l[(size_t) i].isThere() && (then == SongSlot::random || i != slot) ? 1 : 0;
            int left = (int) (luck (count, luckOf, 130) * (float) there);
            for (int i = 0; i < songColumns; ++i)
                if (l[(size_t) i].isThere() && (then == SongSlot::random || i != slot) && left-- == 0)
                    return i;
            return slot; // the only one
        }
        return stepped (l, slot, 1);
    }
};

// A song with its patterns, as the audio thread plays it: made afresh whenever the song or a pattern of it is changed. The
// patterns in it are played like any others, and may be shown and edited as they play.
struct SongPlan
{
    bool isOn = false;
    Song song;
    std::array<std::array<std::unique_ptr<Pattern>, numSlots>, numSequencers> patterns;
    Pattern silence;

    Pattern& of (int sequencer, int column) noexcept
    {
        const int n = song.lanes[(size_t) sequencer][(size_t) column].pattern;
        auto* p = n >= 1 && n <= numSlots ? patterns[(size_t) sequencer][(size_t) (n - 1)].get() : nullptr;
        return p != nullptr ? *p : silence;
    }
};
} // namespace omega::oxione
