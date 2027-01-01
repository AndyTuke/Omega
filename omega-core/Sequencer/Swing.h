#pragma once

#include <cstdint>

namespace omega
{
// Swing that stretches the first half of every beat and squeezes the second, in whole ticks.
struct Swing
{
    std::uint32_t beat = 24, middle = 12, end = 0xffffffffu; // ticks of a beat and of its first half, and of the whole pattern

    // Where a tick of the straight pattern falls.
    constexpr std::uint32_t at (std::uint32_t tick) const noexcept
    {
        const std::uint32_t half = beat / 2;
        if (middle == half)
            return tick;
        const std::uint32_t start = tick / beat * beat, in = tick - start;
        const std::uint32_t there = start + (in < half ? (in * middle + half / 2) / half : middle + ((in - half) * (beat - middle) + half / 2) / half);
        return there < end ? there : end - 1;
    }
    // And back: the last tick of the straight pattern that has come by now.
    constexpr std::uint32_t straight (std::uint32_t now) const noexcept
    {
        const std::uint32_t start = now / beat * beat;
        std::uint32_t best = now;
        for (std::uint32_t t = start; t < start + beat && t < end && at (t) <= now; ++t)
            best = t;
        return best;
    }
};
} // namespace omega
