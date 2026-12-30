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

// A number from 0 to just under 1 that depends only on the count, the track and what it is for: the same at the same place
// in the song every time.
inline float luck (std::int64_t count, int track, std::uint32_t purpose) noexcept
{
    std::uint64_t x = (std::uint64_t) count * 0x9E3779B97F4A7C15ull + (std::uint64_t) (track + 1) * 0xBF58476D1CE4E5B9ull + purpose * 0x94D049BB133111EBull;
    x ^= x >> 30; x *= 0xBF58476D1CE4E5B9ull;
    x ^= x >> 27; x *= 0x94D049BB133111EBull;
    x ^= x >> 31;
    return (float) (x >> 40) / 16777216.0f;
}
} // namespace omega
