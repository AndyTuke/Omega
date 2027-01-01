#pragma once

#include "Sequencer/Sp12Memory.h"

#include <Sequencer/HitRecorder.h>

namespace omega::sp12
{
// Writes sounds into the segment as they are played, on the nearest place auto correct allows, and takes them out again.
class Sp12Recorder
{
public:
    void reset() noexcept { places.reset(); }

    // Played by hand just after this tick of the segment. False when the memory is full.
    bool write (Memory& m, int segment, std::uint32_t now, Hit hit) noexcept
    {
        const auto swing = m.segments[(std::size_t) segment].swung();
        hit.tick = places.nearest (swing, now, (std::uint32_t) corrections[m.correction]);
        if (! m.write (segment, hit))
            return false;
        places.written (hit.sound, swing, hit.tick, now);
        return true;
    }

    // True once for a hit that was written ahead of the music: it is not to sound a second time.
    bool hasSounded (const Hit& h) noexcept { return places.hasSounded (h.sound, h.tick); }

    // Takes out what these sounds play at this tick, if it is one auto correct stops at.
    static bool erase (Memory& m, int segment, std::uint32_t now, std::uint32_t sounds) noexcept
    {
        const auto swing = m.segments[(std::size_t) segment].swung();
        const auto grid = (std::uint32_t) corrections[m.correction];
        return m.remove (segment, [&] (const Hit& h) { return (sounds >> h.sound & 1u) != 0 && h.tick % grid == 0 && swing.at (h.tick) == now; });
    }

private:
    HitRecorder<numSounds> places;
};
} // namespace omega::sp12
