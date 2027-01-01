#pragma once

#include "Sequencer/Sp12Kit.h"

#include <Sequencer/HitList.h>
#include <Sequencer/Swing.h>

#include <algorithm>
#include <array>
#include <cstdint>

namespace omega::sp12
{
inline constexpr int ticksPerBeat = 96; // a quarter note
inline constexpr int numSegments = 100, numSongs = 100, maxSteps = 99;

// What the lists offer, in ticks. The last auto correct is HiRes: where it was played.
inline constexpr int corrections[] = { 96, 64, 48, 32, 24, 16, 12, 8, 1 }, numCorrections = 9, hiRes = 8;
inline constexpr const char* correctionNames[] = { "1/4", "1/4t", "1/8", "1/8t", "1/16", "1/16t", "1/32", "1/32t", "HiRes" };
// The metronome's and a song's trigger steps: 0 is off, the last a click of 24 to a beat.
inline constexpr int clicks[] = { 0, 96, 64, 48, 32, 24, 16, 12, 8, 4 }, numClicks = 10;
inline constexpr const char* clickNames[] = { "Off", "1/4", "1/4t", "1/8", "1/8t", "1/16", "1/16t", "1/32", "1/32t", "Click" };
inline constexpr int swings[] = { 50, 54, 58, 63, 67, 71 }, numSwings = 6; // the off-beat 12 to 17 twenty-fourths into its beat
inline constexpr int beatValues[] = { 4, 8, 16, 32 }, numBeatValues = 4;
inline constexpr int slowest = 400, fastest = 2400; // tempos, in tenths

// One hit. tune is how it was played, unless that was the middle: then it goes with the mix.
struct Hit
{
    std::uint32_t tick = 0;
    std::uint8_t sound = 0, velocity = 127, tune = middleTune, spare = 0;
    bool isSameDrum (const Hit& h) const noexcept { return sound == h.sound; }
};

struct Segment
{
    std::uint32_t ticks = 2 * 4 * ticksPerBeat;
    std::uint16_t count = 0;
    std::uint8_t bars = 2, extraBeats = 0, beats = 4, beatValue = 0, swing = 0, recorded = 0; // beatValue and swing: places in the lists above
    int ticksPerMark() const noexcept { return 4 * ticksPerBeat / beatValues[beatValue]; }    // of its time signature
    int ticksPerBar() const noexcept { return beats * ticksPerMark(); }
    void measure() noexcept { ticks = (std::uint32_t) std::max (ticksPerMark(), (bars * beats + extraBeats) * ticksPerMark()); }
    bool isUneven() const noexcept { return ticks % (std::uint32_t) ticksPerMark() != 0; }
    omega::Swing swung() const noexcept { return { ticksPerBeat, (std::uint32_t) ((12 + swing) * ticksPerBeat / 24), ticks }; }
};

struct Step
{
    enum Kind : std::uint8_t { blank, segment, repeat, endRepeat, mix, tempo, subSong, trigger, end, loop, link };
    std::uint8_t kind = blank;
    std::int8_t number = 0;  // of the segment, the song, the mix or the trigger; how often; the tempo's change
    std::uint8_t beats = 0;  // how long a change of tempo takes
    bool isEnd() const noexcept { return kind >= end; }
};

struct Song
{
    std::uint16_t tempo = 1200; // in tenths
    std::uint8_t count = 0, first = 0; // first: the step it is started at
    std::array<Step, maxSteps> steps {};
};

// What is recorded: the hits of all segments one after another, and the songs. Saved as it is.
struct Memory
{
    static constexpr int capacity = 8000;

    std::uint32_t version = 1;
    std::uint8_t segment = 0, song = 0, playsSong = 1, correction = 4, metronome = 1;
    std::array<std::uint8_t, 3> spare {};
    std::array<Segment, numSegments> segments {};
    std::array<Song, numSongs> songs {};
    std::array<Hit, capacity> hits {};

    Segment& current() noexcept { return segments[segment]; }
    const Segment& current() const noexcept { return segments[segment]; }
    Song& currentSong() noexcept { return songs[song]; }
    const Song& currentSong() const noexcept { return songs[song]; }

    omega::HitList<Hit, Segment> list() noexcept { return { hits.data(), segments.data(), numSegments, capacity }; }
    int firstHit (int s) const noexcept
    {
        int at = 0;
        for (int i = 0; i < s; ++i)
            at += segments[(std::size_t) i].count;
        return at;
    }
    int numHits() const noexcept { return firstHit (numSegments); }
    int percentLeft() const noexcept { return (capacity - numHits()) * 100 / capacity; }
    bool write (int s, const Hit& h) noexcept { return list().write (s, h, true); } // false when there is no room
    template <typename Which>
    bool remove (int s, Which&& which) noexcept { return list().remove (s, which); }

    void erase (int s) noexcept
    {
        remove (s, [] (const Hit&) { return true; });
        segments[(std::size_t) s] = {};
    }
    // Over whatever the other one held.
    bool copy (int from, int to) noexcept
    {
        if (from == to || numHits() - segments[(std::size_t) to].count + segments[(std::size_t) from].count > capacity)
            return false;
        erase (to);
        list().append (from, to, 0);
        const auto count = segments[(std::size_t) to].count;
        segments[(std::size_t) to] = segments[(std::size_t) from];
        segments[(std::size_t) to].count = count;
        return true;
    }
    // Makes a segment so many times as long, playing the same each time.
    bool repeat (int s, int times) noexcept
    {
        auto& g = segments[(std::size_t) s];
        if (times < 2 || g.bars * times > 99 || numHits() + g.count * (times - 1) > capacity)
            return false;
        const auto once = g;
        for (int i = 1; i < times; ++i)
        {
            // Only the first round is copied: what has been added lies behind it.
            const int first = firstHit (s);
            auto all = list();
            const int total = all.size();
            std::copy_backward (hits.begin() + first + g.count, hits.begin() + total, hits.begin() + total + once.count);
            for (int h = 0; h < once.count; ++h)
            {
                auto& made = hits[(std::size_t) (first + g.count + h)];
                made = hits[(std::size_t) (first + h)];
                made.tick += (std::uint32_t) i * once.ticks;
            }
            g.count = (std::uint16_t) (g.count + once.count);
        }
        const int allBeats = (once.bars * once.beats + once.extraBeats) * times;
        g.bars = (std::uint8_t) std::min (99, allBeats / once.beats);
        g.extraBeats = (std::uint8_t) (allBeats % once.beats);
        g.ticks = once.ticks * (std::uint32_t) times;
        return true;
    }

    bool repair() noexcept
    {
        int all = 0;
        for (const auto& s : segments)
            all += s.count;
        if (version != 1 || all > capacity)
            return false;
        segment = std::min<std::uint8_t> (segment, numSegments - 1);
        song = std::min<std::uint8_t> (song, numSongs - 1);
        playsSong = playsSong != 0 ? 1 : 0;
        correction = std::min<std::uint8_t> (correction, numCorrections - 1);
        metronome = std::min<std::uint8_t> (metronome, numClicks - 1);
        int at = 0;
        for (auto& s : segments)
        {
            s.beats = (std::uint8_t) std::clamp<int> (s.beats, 1, 99);
            s.bars = std::min<std::uint8_t> (s.bars, 99);
            s.extraBeats = std::min<std::uint8_t> (s.extraBeats, 99);
            s.beatValue = std::min<std::uint8_t> (s.beatValue, numBeatValues - 1);
            s.swing = std::min<std::uint8_t> (s.swing, numSwings - 1);
            if (s.ticks < 1 || s.ticks > 4000000u)
                s.measure();
            const auto begin = hits.begin() + at, end = begin + s.count;
            for (auto h = begin; h != end; ++h)
            {
                h->tick = std::min (h->tick, s.ticks - 1);
                h->sound = std::min<std::uint8_t> (h->sound, numSounds - 1);
                h->velocity = (std::uint8_t) std::clamp<int> (h->velocity, 1, 127);
                h->tune = std::min<std::uint8_t> (h->tune, topTune);
            }
            std::stable_sort (begin, end, [] (const Hit& a, const Hit& b) { return a.tick < b.tick; });
            at += s.count;
        }
        for (auto& s : songs)
        {
            s.tempo = (std::uint16_t) std::clamp<int> (s.tempo, slowest, fastest);
            s.count = std::min<std::uint8_t> (s.count, maxSteps);
            s.first = std::min<std::uint8_t> (s.first, maxSteps - 1);
            for (auto& e : s.steps)
            {
                const int most = e.kind == Step::mix ? numMixes - 1 : e.kind == Step::trigger ? numClicks - 1 : 99;
                e.kind = e.kind > Step::link ? (std::uint8_t) Step::blank : e.kind;
                e.number = (std::int8_t) std::clamp<int> (e.number, e.kind == Step::tempo ? -99 : 0, most);
                e.beats = std::min<std::uint8_t> (e.beats, 32);
            }
        }
        return true;
    }
};
} // namespace omega::sp12
