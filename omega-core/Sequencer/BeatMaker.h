#pragma once

#include <Sequencer/Random.h>

#include <algorithm>
#include <cstdint>

// Rhythms made up on the spot, as a bit for each step (step 1 is bit 0): plain functions, for any thread and any sequencer.
namespace omega
{
// So many hits spread as evenly as they will go (Bjorklund's rhythms, by Bresenham's line), the first on step 1.
inline std::uint64_t euclid (int hits, int steps) noexcept
{
    steps = std::clamp (steps, 1, 64);
    hits = std::clamp (hits, 0, steps);
    std::uint64_t out = 0;
    for (int i = 0; i < steps; ++i)
        if (i * hits % steps < hits)
            out |= std::uint64_t { 1 } << i;
    return out;
}

enum class BeatFeel { straight, syncopated, odd, counted }; // on the beat; around it; anywhere; in threes, fives and sevens
enum class BeatRole { kick, snare, low, high, closedHat, openHat };

// A drum's part in a beat of `steps` sixteenths. fullness 0 to 1: how much goes on. The same seed gives the same beat.
inline std::uint64_t makeBeat (BeatRole role, BeatFeel feel, float fullness, int steps, std::uint32_t seed) noexcept
{
    Random dice (seed * 7919u + (std::uint32_t) role * 104729u + 1u);
    for (int i = 0; i < 4; ++i)
        dice.nextU32();
    steps = std::clamp (steps, 1, 64);

    // In threes, fives and sevens every drum has an even spread of its own, turned round a little.
    if (feel == BeatFeel::counted)
    {
        constexpr int groups[] = { 3, 5, 7 };
        const int every = groups[dice.nextU32() % 3], inBar = std::min (steps, 16);
        const int hits = role == BeatRole::closedHat ? 5 + (int) (6.0f * fullness) + (int) (dice.nextU32() % 2) : role == BeatRole::openHat ? 1 + (int) (dice.nextU32() % 2)
                                                                                                                 : std::max (1, inBar / every - (role == BeatRole::snare ? 1 : 0) + (int) (2.0f * fullness * dice.nextUnit()));
        const int turn = role == BeatRole::kick ? 0 : role == BeatRole::snare ? 4 : (int) (dice.nextU32() % 5);
        const auto spread = euclid (hits, inBar);
        std::uint64_t out = 0;
        for (int i = 0; i < steps; ++i)
            if ((spread >> ((i + inBar - turn % inBar) % inBar) & 1u) != 0)
                out |= std::uint64_t { 1 } << i;
        return out;
    }

    // How likely a hit is on each of a bar's sixteenths: where the drum belongs, and where it goes once the beat gets busier.
    const auto likely = [&] (int i) -> float
    {
        const int beat = i / 4 % 4, in = i % 4;
        const float busy = feel == BeatFeel::straight ? 0.18f * fullness : feel == BeatFeel::syncopated ? 0.2f + 0.3f * fullness : 0.25f + 0.35f * fullness;
        switch (role)
        {
            case BeatRole::kick:
                if (i % 16 == 0) return 1.0f;
                if (in == 0) return feel == BeatFeel::straight ? 1.0f : feel == BeatFeel::syncopated ? (beat == 2 ? 0.5f : 0.1f) : 0.3f;
                return in == 2 ? busy : 0.6f * busy;
            case BeatRole::snare:
                if (in == 0 && beat % 2 == 1) return feel == BeatFeel::odd ? 0.6f : 1.0f;
                return in == 0 ? 0.0f : 0.45f * busy;
            case BeatRole::low:
                return in == 0 ? (feel == BeatFeel::straight ? 0.1f : 0.2f) : 0.9f * busy + (in == 3 ? 0.1f : 0.0f);
            case BeatRole::high:
                return in == 2 ? 0.2f + 0.5f * busy : 0.4f * busy;
            case BeatRole::closedHat:
                return in % 2 == 0 ? (feel == BeatFeel::odd ? 0.7f : 0.95f) : 0.15f + 0.9f * fullness * (feel == BeatFeel::straight ? 0.7f : 1.0f);
            case BeatRole::openHat:
                return in == 2 ? (feel == BeatFeel::straight ? 0.35f + 0.4f * fullness : 0.3f) : in == 0 ? 0.0f : 0.15f * busy;
        }
        return 0.0f;
    };
    // The second bar is the first again but for its last beat, and so on for longer ones: a beat, not a scatter.
    std::uint64_t bar = 0, out = 0;
    for (int i = 0; i < 16; ++i)
        if (dice.nextUnit() < likely (i))
            bar |= std::uint64_t { 1 } << i;
    for (int i = 0; i < steps; ++i)
    {
        const bool isTurn = i >= 16 && i % 16 >= 12;
        if (isTurn ? dice.nextUnit() < likely (i) : (bar >> (i % 16) & 1u) != 0)
            out |= std::uint64_t { 1 } << i;
    }
    return out;
}
} // namespace omega
