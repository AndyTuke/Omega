#pragma once

#include "Audio/BoomChickParams.h"

#include <algorithm>
#include <atomic>
#include <cstdint>

namespace omega::boomchick
{
// What the machine remembers besides its sequences: the sixteen songs, which drums ROLL and CHANCE act on while they are held
// down, and each drum's MIDI channel. Any thread may read and write it at any time.
class BoomChickMemory
{
public:
    BoomChickMemory() noexcept { clear(); }

    // ---- Songs: saved sequences one after another
    int songParts (int song) const noexcept
    {
        int n = 0;
        while (n < songLength && part (song, n) >= 0)
            ++n;
        return n;
    }
    int part (int song, int place) const noexcept { return parts[(std::size_t) (song * songLength + place)].load (relaxed); }
    void setPart (int song, int place, int save) noexcept { parts[(std::size_t) (song * songLength + place)].store ((std::int8_t) std::clamp (save, -1, numSaves - 1), relaxed); }
    bool loops (int song) const noexcept { return (loopBits.load (relaxed) >> song & 1u) != 0; }
    void setLoops (int song, bool shouldLoop) noexcept
    {
        if (shouldLoop) loopBits.fetch_or (1u << song, relaxed);
        else            loopBits.fetch_and (~(1u << song), relaxed);
    }
    void clearSong (int song) noexcept
    {
        for (int i = 0; i < songLength; ++i)
            setPart (song, i, -1);
        setLoops (song, true);
    }

    // ---- What ROLL and CHANCE do while held, and the channels (1 to 16)
    static constexpr std::uint32_t allTracks = (1u << numTracks) - 1u, hats = 1u << closedTrack | 1u << openTrack;
    std::atomic<std::uint32_t> rolledTracks { hats }, doubtedTracks { allTracks };
    std::atomic<int> rolls { 2 }, chance { 10 };
    std::atomic<int> channels[numTracks] {};

    void clear() noexcept
    {
        for (int s = 0; s < numSongs; ++s)
            clearSong (s);
        rolledTracks = hats;
        doubtedTracks = allTracks;
        rolls = 2;
        chance = 10;
        for (auto& c : channels)
            c = 10;
    }

private:
    static constexpr auto relaxed = std::memory_order_relaxed;
    std::atomic<std::int8_t> parts[numSongs * songLength] {};
    std::atomic<std::uint32_t> loopBits { 0xFFFFu };
};
} // namespace omega::boomchick
