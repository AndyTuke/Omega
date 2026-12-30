#pragma once

#include <Sequencer/Random.h>

#include <array>
#include <cstdint>

namespace omega::oxione
{
// When a step plays: a chance from 0 to 100 percent, or one of the rules that follow, all as one number.
namespace when
{
struct Ratio { int turn, of; };
constexpr int numRatios = 35; // 1:2, 2:2, 1:3 ... 8:8
constexpr std::array<Ratio, numRatios> makeRatios()
{
    std::array<Ratio, numRatios> all {};
    size_t i = 0;
    for (int of = 2; of <= 8; ++of)
        for (int turn = 1; turn <= of; ++turn)
            all[i++] = { turn, of };
    return all;
}
inline constexpr auto ratios = makeRatios();

enum : int
{
    never = 0, always = 100,
    firstRatio = 101, firstNotRatio = firstRatio + numRatios, // A:B, the A-th of every B times round; and all but that
    before = firstNotRatio + numRatios, notBefore,            // as the last step before it with a rule did, or not
    first, notFirst, flow, notFlow,                           // the first time round; while FLOW is held
    numConditions
};

struct Now { std::int64_t round; float luck; bool lastPassed, flowHeld; };

inline bool passes (int condition, const Now& now) noexcept
{
    if (condition <= always)
        return now.luck * 100.0f < (float) condition;
    if (condition < before)
    {
        const bool inverted = condition >= firstNotRatio;
        const auto& r = ratios[(size_t) (condition - (inverted ? firstNotRatio : firstRatio))];
        return (now.round % r.of == r.turn - 1) != inverted;
    }
    switch (condition)
    {
        case before:    return now.lastPassed;
        case notBefore: return ! now.lastPassed;
        case first:     return now.round == 0;
        case notFirst:  return now.round != 0;
        case flow:      return now.flowHeld;
        case notFlow:   return ! now.flowHeld;
        default:        return true;
    }
}
} // namespace when
} // namespace omega::oxione
