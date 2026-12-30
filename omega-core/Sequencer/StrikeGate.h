#pragma once

#include <cstdint>
#include <utility>

namespace omega
{
// A gate socket that goes down for a thousandth of a second between two notes that touch, so that the second is heard as one.
class StrikeGate
{
public:
    void reset() noexcept { *this = {}; }
    // strike: another number for each new note.
    bool process (bool on, std::uint32_t strike, double sampleRate) noexcept
    {
        if (on && std::exchange (last, strike) != strike && isHigh)
            lowFor = (int) (0.001 * sampleRate);
        return hold (on);
    }
    bool hold (bool on) noexcept // of something that is not a note
    {
        isHigh = on;
        if (lowFor > 0)
        {
            --lowFor;
            return false;
        }
        return on;
    }
    bool wasHigh() const noexcept { return isHigh; }

private:
    std::uint32_t last = 0;
    int lowFor = 0;
    bool isHigh = false;
};
} // namespace omega
