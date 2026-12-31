#pragma once

#include <Sequencer/Random.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <string_view>
#include <utility>

namespace omega::bassline
{
inline constexpr int numSteps = 16, numKeys = 13, numGroups = 4, patternsPerGroup = 16, numTracks = 7, maxBars = 255;

// A note of a pattern: one of the thirteen keys, an octave down, up or neither, and its two marks.
struct Note
{
    std::uint8_t key = 0, octave = 1, accent = 0, slide = 0;
    int semitones() const noexcept { return (int) key + 12 * ((int) octave - 1); } // from the low C
    bool operator== (const Note&) const = default;
};
enum class Time : std::uint8_t { note, tie, rest };

// Notes and their timing are two lists, as on the original: the first step that is a note plays the first note, and so on.
// Only bytes, so a pattern can be saved whole.
struct Pattern
{
    std::array<Note, numSteps> notes {};
    std::array<Time, numSteps> times;
    std::uint8_t length = numSteps, triplets = 0;

    Pattern() noexcept { times.fill (Time::rest); }
    int steps() const noexcept { return std::clamp<int> (length, 1, numSteps); }
    // Which of the notes sounds at a step, or -1 for none.
    int noteAt (int step) const noexcept
    {
        if (times[(size_t) step] == Time::rest)
            return -1;
        int found = -1;
        for (int i = 0; i <= step; ++i)
            found = times[(size_t) i] == Time::note ? countBefore (i) : times[(size_t) i] == Time::rest ? -1 : found;
        return found;
    }
    int countBefore (int step) const noexcept { return (int) std::count (times.begin(), times.begin() + step, Time::note); }
};

struct Bar
{
    std::uint8_t pattern = 0, transpose = 0;
    bool operator== (const Bar&) const = default;
};
struct Track
{
    std::uint8_t length = 1;
    std::array<Bar, maxBars> bars {};
    int size() const noexcept { return std::max<int> (1, length); }
};

struct Memory
{
    std::uint32_t version = 2;
    std::array<std::array<Pattern, patternsPerGroup>, numGroups> patterns;
    std::array<Track, numTracks> tracks {};
    std::array<std::uint8_t, numTracks> signs {}; // the bar D.S. goes back to, from 1; 0 for none. Not in version 1
};

// A pattern in one line: a letter C to B or c for the high C, with # for a sharp; before it ' for an octave up or , for one
// down; after it ! for an accent and ~ for a slide. - is a tie and . a rest.
inline Pattern readPattern (std::string_view text, bool triplets = false) noexcept
{
    constexpr std::string_view letters = "C D EF G A Bc";
    Pattern p;
    int step = 0, note = 0;
    Note next;
    for (size_t i = 0; i < text.size() && step < numSteps; ++i)
    {
        const char c = text[i];
        if (c == ' ')
            continue;
        if (c == '\'') { next.octave = 2; continue; }
        if (c == ',')  { next.octave = 0; continue; }
        if (c == '.' || c == '-')
        {
            p.times[(size_t) step++] = c == '.' ? Time::rest : Time::tie;
            continue;
        }
        const auto key = letters.find (c);
        if (key == std::string_view::npos)
            continue;
        next.key = (std::uint8_t) key;
        for (; i + 1 < text.size(); ++i)
            if (text[i + 1] == '#')      ++next.key;
            else if (text[i + 1] == '!') next.accent = 1;
            else if (text[i + 1] == '~') next.slide = 1;
            else break;
        p.notes[(size_t) note++] = std::exchange (next, Note {});
        p.times[(size_t) step++] = Time::note;
    }
    p.length = (std::uint8_t) std::max (1, step);
    p.triplets = triplets ? 1 : 0;
    return p;
}

// RAND: a line that stays near its root, on a minor scale.
inline Pattern randomPattern (Random& dice, int length, bool triplets) noexcept
{
    constexpr std::uint8_t scale[] = { 0, 0, 0, 3, 5, 7, 7, 10, 12 };
    Pattern p;
    p.length = (std::uint8_t) length;
    p.triplets = triplets ? 1 : 0;
    for (int i = 0; i < numSteps; ++i)
    {
        auto& n = p.notes[(size_t) i];
        n.key = scale[(size_t) (dice.nextUnit() * 8.999f)];
        const float up = dice.nextUnit();
        n.octave = up < 0.2f ? 0 : up > 0.75f ? 2 : 1;
        n.accent = dice.nextUnit() < 0.28f;
        n.slide = dice.nextUnit() < 0.22f;
        const float when = dice.nextUnit();
        p.times[(size_t) i] = i == 0 || when < 0.68f ? Time::note : when < 0.78f ? Time::tie : Time::rest;
    }
    return p;
}

// Our own lines, in the first two groups; the rest are empty.
inline Memory startingMemory() noexcept
{
    Memory m;
    constexpr std::string_view first[] = {
        "C C 'C! C D#~ C G ,A#~ C C! 'C~ C F D# C! ,G",   "C! . C~ 'C . C D#! . C . 'C!~ G . D#~ C .",
        "A . A 'A! . A~ G A . ,A 'A . A!~ 'E . G",        "C - 'C . C! . G~ A# - G . F! . D#~ C .",
        "F F! ,F F 'F~ F D# F G#! F ,F F~ 'F F! D# C",    "G . . G! . G~ A# . 'G . . 'G! . F~ D .",
        "E! E~ 'E E G E! ,E E~ B E 'E! E~ D E G! F#",     "C . 'C~ G . D#! . C C . 'C~ A# . G! . F",
        "C - - . D#! - . . G~ - C . . . 'C! -",           "D 'D! D . D~ F . D ,D . D! 'D~ C . A .",
        ",A . ,A . 'A! ,A . C~ ,A . E . 'E!~ D C .",      "C! C C C! C C C! C C C! C C C! C 'C!~ 'C",
        "G~ A#~ 'C~ G F! . D# . G~ A#~ 'D#~ 'C G! . F .", "C . . . C . . . C . . . C . 'C!~ .",
        "F#! . F# 'F# . F#~ A . F#! . 'F# B~ A . E F#",   "C D# F F#! F D# C! . 'C~ A# G F!~ D# . C ." };
    constexpr std::string_view second[] = {
        "C G 'C! D#~ G 'C C! 'G~ D# G 'C D#!",            "A . 'A!~ E . A C . 'A! G~ E .",
        "F! F 'F~ F G# F! ,F G#~ 'C F! D# F",             "C - G! . D#~ F . 'C! A#~ G - ." };
    for (size_t i = 0; i < std::size (first); ++i)
        m.patterns[0][i] = readPattern (first[i]);
    for (size_t i = 0; i < std::size (second); ++i)
        m.patterns[1][i] = readPattern (second[i], true);
    for (int t = 0; t < 2; ++t) // the first two tracks go through a few of them
    {
        auto& track = m.tracks[(size_t) t];
        track.length = 8;
        constexpr std::uint8_t path[2][8] = { { 0, 0, 4, 0, 0, 0, 6, 7 }, { 1, 1, 3, 3, 1, 1, 8, 5 } }, moves[2][8] = { { 0, 0, 0, 0, 5, 5, 0, 0 }, { 0, 0, 3, 3, 0, 0, 0, 0 } };
        for (size_t b = 0; b < 8; ++b)
            track.bars[b] = { path[t][b], moves[t][b] };
    }
    return m;
}
} // namespace omega::bassline
