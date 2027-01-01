#pragma once

#include "Sequencer/DrumtraksMemory.h"

#include <algorithm>
#include <cstdint>

namespace omega::drumtraks
{
// Where a hit falls once its pattern's swing is applied. Swing stretches the first half of every beat and squeezes the second,
// in whole ticks, which is why the original offers the six amounts it does.
constexpr std::uint32_t swungTick (const Pattern& p, std::uint32_t tick) noexcept
{
    if (p.swing == 0 || ! p.canSwing())
        return tick;
    const std::uint32_t beat = tick / ticksPerBeat * ticksPerBeat, in = tick - beat, middle = 12u + p.swing;
    const std::uint32_t there = beat + (in < 12 ? (in * middle + 6) / 12 : middle + ((in - 12) * (24 - middle) + 6) / 12);
    return there < p.ticks ? there : p.ticks - 1;
}

// Goes through the chosen pattern round and round, or through a song's steps, one tick at a time. What is chosen while it
// plays waits for the end of the pattern or the song.
class DrumtraksPlayer
{
public:
    void start (bool ofSong, bool recording) noexcept
    {
        *this = {};
        playsSong = ofSong;
        records = recording;
    }
    void setRecording (bool on) noexcept { records = on; }

    // The next tick is this many into the music.
    void placeAt (const Memory& m, std::int64_t ticks, bool ofSong, bool recording, int panelTempo) noexcept
    {
        start (ofSong, recording);
        if (ticks < 0)
        {
            waits = -ticks;
            return;
        }
        if (ofSong) // whole rounds leave it where it was, but for changes that add up, and those are at their limit after 15
        {
            std::int64_t round = 0;
            for (int i = 0; i < m.songAt (m.song).count; ++i)
                if (const auto s = m.songAt (m.song).steps[(size_t) i]; s.kind() == Step::Kind::pattern)
                    round += m.patternAt (s.pattern()).ticks;
            if (round > 0 && ticks / round > 32)
                ticks -= (ticks / round - 32) * round;
        }
        if (! next (m, panelTempo))
            return;
        if (! ofSong)
            ticks %= m.patternAt (now).ticks;
        while (ticks >= m.patternAt (now).ticks)
        {
            ticks -= m.patternAt (now).ticks;
            if (! next (m, panelTempo))
                return;
        }
        at = (std::uint32_t) ticks;
        stands = true;
    }

    // Goes on by a tick. False before the beginning and after the end.
    bool advance (const Memory& m, int panelTempo) noexcept
    {
        fresh = false;
        if (ended)
            return false;
        if (waits > 0)
        {
            --waits;
            return false;
        }
        if (stands)
            stands = false;
        else if (now < 0 || ++at >= m.patternAt (now).ticks)
        {
            if (! next (m, panelTempo))
                return false;
        }
        fresh = at == 0;
        return true;
    }

    bool hasEnded() const noexcept { return ended; }
    bool isAtStart() const noexcept { return fresh; } // of a pattern, for the tick just played
    int pattern() const noexcept { return now; }      // the one playing, or -1
    int step() const noexcept { return std::max (place, 0); }
    std::uint32_t tick() const noexcept { return at; }
    int volumeChange() const noexcept { return louder; }
    int songTempo() const noexcept { return tempoPlace; } // its place in the table, or -1 for the panel's
    void usePanelTempo() noexcept { tempoPlace = -1; }

private:
    bool end() noexcept { ended = true; now = -1; return false; }

    bool next (const Memory& m, int panelTempo) noexcept
    {
        at = 0;
        if (! playsSong)
        {
            now = m.pattern;
            return (m.isEmpty (now) && ! records) || now >= numPatterns ? end() : true;
        }
        for (int seen = 0; seen <= 2 * maxSteps; ++seen)
        {
            if (song < 0 || place + 1 >= m.songAt (song).count) // from the top: of the song chosen meanwhile, if there is one
            {
                if (song != m.song)
                {
                    song = m.song;
                    louder = 0;
                    tempoPlace = m.songAt (song).initialTempo - 1;
                }
                place = -1;
                if (m.isEmptySong (song))
                    return end();
            }
            const auto s = m.songAt (song).steps[(size_t) ++place];
            switch (s.kind())
            {
                case Step::Kind::pattern:
                    now = s.pattern();
                    return m.isEmpty (now) ? end() : true;
                case Step::Kind::volume: louder = std::clamp (louder + s.change(), -topSetting, topSetting); break;
                case Step::Kind::tempo:  tempoPlace = std::clamp ((tempoPlace < 0 ? panelTempo : tempoPlace) + s.change(), 0, numTempos - 1); break;
                case Step::Kind::blank:  break;
            }
        }
        return end(); // a song without a pattern
    }

    bool playsSong = false, records = false, ended = false, stands = false, fresh = false;
    int now = -1, song = -1, place = -1, louder = 0, tempoPlace = -1;
    std::uint32_t at = 0;
    std::int64_t waits = 0;
};
} // namespace omega::drumtraks
