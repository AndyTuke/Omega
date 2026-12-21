#pragma once

#include <cstdint>

namespace omega
{
// A small deterministic random generator (xorshift32) whose whole state is one number, so a
// generative sequence can be saved with the project and replayed exactly. Not for audio noise:
// see WhiteNoise for that.
class Random
{
public:
    explicit Random (std::uint32_t seed = 0x2545F491u) noexcept { setState (seed); }

    std::uint32_t getState() const noexcept { return state; }
    void setState (std::uint32_t newState) noexcept { state = newState != 0 ? newState : 0x2545F491u; }

    std::uint32_t nextU32() noexcept
    {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return state;
    }

    // 0 up to (just under) 1.
    float nextUnit() noexcept { return (float) (nextU32() >> 8) * (1.0f / 16777216.0f); }

    // -1 up to (just under) +1.
    float nextBipolar() noexcept { return nextUnit() * 2.0f - 1.0f; }

    // True with the given probability (0 never, 1 always).
    bool chance (float probability) noexcept { return nextUnit() < probability; }

private:
    std::uint32_t state = 0x2545F491u;
};
} // namespace omega
