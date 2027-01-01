#pragma once

#include "Sequencer/DrumtraksMemory.h"

#include <Sequencer/HitRecorder.h>

namespace omega::drumtraks
{
// Writes drums into the pattern as they are played, on the nearest place error correct allows, and takes out the ones whose
// key is held in ERASE INSTRUMENT.
class DrumtraksRecorder
{
public:
    void reset() noexcept { places.reset(); }

    // Played by hand just after this tick of the pattern. False when the memory is full.
    bool write (Memory& m, int pattern, std::uint32_t now, Hit hit) noexcept
    {
        const auto& p = m.patternAt (pattern);
        const auto swing = p.swung();
        hit.tick = places.nearest (swing, now, (std::uint32_t) p.correctionTicks());
        if (! m.write (pattern, hit))
            return false;
        places.written (hit.drum, swing, hit.tick, now);
        return true;
    }

    // True once for a hit that was written ahead of the music: it is not to sound a second time.
    bool hasSounded (const Hit& h) noexcept { return places.hasSounded (h.drum, h.tick); }

    // Takes out what these drums play at this tick.
    static bool erase (Memory& m, int pattern, std::uint32_t now, std::uint32_t drums) noexcept
    {
        const auto swing = m.patternAt (pattern).swung();
        return m.remove (pattern, [&] (const Hit& h) { return (drums >> h.drum & 1u) != 0 && swing.at (h.tick) == now; });
    }

    // The knobs as they stand, kept with the pattern for this drum: what has none of its own yet takes them, and what is
    // recorded from now on will.
    static void program (Memory& m, int pattern, int drum, int volume, int tuning) noexcept
    {
        if (pattern >= numPatterns)
            return;
        auto& p = m.patterns[(size_t) pattern];
        p.programmed |= (std::uint16_t) (1 << drum);
        for (int i = 0, first = m.firstHit (pattern); i < p.count && ! m.isFull(); ++i)
            if (auto& h = m.hits[(size_t) (first + i)]; h.drum == drum && ! h.is (Hit::programmed))
            {
                h.flags |= Hit::programmed;
                h.volume = (std::uint8_t) volume;
                h.tuning = (std::uint8_t) tuning;
            }
    }

private:
    HitRecorder<numDrums> places;
};
} // namespace omega::drumtraks
