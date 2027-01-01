#pragma once

#include <Sequencer/Swing.h>

#include <array>
#include <cstddef>
#include <cstdint>

namespace omega
{
// Puts a drum played by hand on the nearest place allowed, and sees to it that one put ahead of the music, which has been heard
// already, does not sound a second time when the music gets there.
template <std::size_t numDrums>
class HitRecorder
{
public:
    HitRecorder() noexcept { reset(); }
    void reset() noexcept { ahead.fill (none); }

    // Played just after this tick. grid: the places allowed, in ticks.
    static std::uint32_t nearest (const Swing& swing, std::uint32_t now, std::uint32_t grid) noexcept
    {
        const auto tick = (swing.straight (now) + grid / 2) / grid * grid;
        return tick >= swing.end ? 0 : tick;
    }
    void written (int drum, const Swing& swing, std::uint32_t tick, std::uint32_t now) noexcept
    {
        const bool roundTheEnd = tick == 0 && now > swing.end / 2;
        ahead[(std::size_t) drum] = swing.at (tick) > now || roundTheEnd ? (std::int64_t) tick : none;
    }
    // True once for a hit that was written ahead.
    bool hasSounded (int drum, std::uint32_t tick) noexcept
    {
        if (ahead[(std::size_t) drum] != (std::int64_t) tick)
            return false;
        ahead[(std::size_t) drum] = none;
        return true;
    }

private:
    static constexpr std::int64_t none = -1;
    std::array<std::int64_t, numDrums> ahead;
};
} // namespace omega
