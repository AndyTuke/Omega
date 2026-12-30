#pragma once

#include <Sequencer/Random.h>

#include <algorithm>
#include <cstdint>

namespace omega
{
// The order a line of steps is played in. Pendulum plays both ends twice, pong once; drunk goes on, stays or goes back by luck.
enum class StepDirection { forwards, reverse, pendulum, random, drunk, pong, count };

// How likely each way to go on is for a drunk line, in parts of whatever they add up to.
struct DrunkWeights { int back = 1, stay = 1, on = 2, skip = 0; };

// Where a drunk line goes from here, by a number from 0 to 1.
inline int drunkStep (const DrunkWeights& w, float l) noexcept
{
    const float at = l * (float) std::max (1, w.stay + w.back + w.on + w.skip);
    return at < (float) w.stay ? 0 : at < (float) (w.stay + w.back) ? -1 : at < (float) (w.stay + w.back + w.on) ? 1 : 2;
}

// How many steps it takes until a line has been everywhere and begins again.
inline int roundOf (StepDirection d, int length) noexcept
{
    return d == StepDirection::pendulum ? 2 * length : d == StepDirection::pong ? std::max (1, 2 * length - 2) : length;
}

// The step, from 0 to length - 1, that a line is on after count steps.
inline int stepAt (StepDirection d, std::int64_t count, int length, int luckOf, const DrunkWeights& weights = {}) noexcept
{
    const auto within = [count] (std::int64_t of) { return (int) (((count % of) + of) % of); };
    switch (d)
    {
        case StepDirection::reverse:  return length - 1 - within (length);
        case StepDirection::pendulum: { const int at = within (2 * length); return at < length ? at : 2 * length - 1 - at; }
        case StepDirection::pong:     { if (length < 2) return 0; const int at = within (2 * length - 2); return at < length ? at : 2 * length - 2 - at; }
        case StepDirection::random:   return std::min (length - 1, (int) (luck (count, luckOf, 1) * (float) length));
        case StepDirection::drunk:
        {
            // Each step depends on the one before it, so it sets out from the first again each time round.
            int at = 0;
            for (auto n = count - within (length) + 1; n <= count; ++n)
                at = (at + drunkStep (weights, luck (n, luckOf, 2)) + length) % length;
            return at;
        }
        default: return within (length);
    }
}
} // namespace omega
