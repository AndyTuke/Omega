#pragma once

#include "Sequencer/DrumtraksMemory.h"
#include "Sequencer/DrumtraksPlayer.h"

#include <array>

namespace omega::drumtraks
{
// Writes drums into the pattern as they are played, on the nearest place error correct allows, and takes out the ones whose
// key is held in ERASE INSTRUMENT.
class DrumtraksRecorder
{
public:
    void reset() noexcept { ahead.fill (-1); }

    // Played by hand just after this tick of the pattern. False when the memory is full.
    bool write (Memory& m, int pattern, std::uint32_t now, Hit hit) noexcept
    {
        const auto& p = m.patternAt (pattern);
        const auto grid = (std::uint32_t) p.correctionTicks();
        const std::uint32_t straight = unswung (p, now);
        hit.tick = (straight + grid / 2) / grid * grid;
        const bool later = swungTick (p, hit.tick) > now || hit.tick >= p.ticks;
        if (hit.tick >= p.ticks)
            hit.tick = 0;
        if (! m.write (pattern, hit))
            return false;
        ahead[hit.drum] = later ? (std::int64_t) hit.tick : -1; // it has sounded already
        return true;
    }

    // True once for a hit that was written ahead of the music: it is not to sound a second time.
    bool hasSounded (const Hit& h) noexcept
    {
        if (ahead[h.drum] != (std::int64_t) h.tick)
            return false;
        ahead[h.drum] = -1;
        return true;
    }

    // Takes out what these drums play at this tick.
    static bool erase (Memory& m, int pattern, std::uint32_t now, std::uint32_t drums) noexcept
    {
        const auto p = m.patternAt (pattern);
        return m.remove (pattern, [&] (const Hit& h) { return (drums >> h.drum & 1u) != 0 && swungTick (p, h.tick) == now; });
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
    static std::uint32_t unswung (const Pattern& p, std::uint32_t now) noexcept
    {
        const std::uint32_t beat = now / ticksPerBeat * ticksPerBeat;
        std::uint32_t best = now;
        for (std::uint32_t t = beat; t < beat + ticksPerBeat && t < p.ticks && swungTick (p, t) <= now; ++t)
            best = t;
        return best;
    }

    std::array<std::int64_t, numDrums> ahead = [] { std::array<std::int64_t, numDrums> none {}; none.fill (-1); return none; }();
};
} // namespace omega::drumtraks
