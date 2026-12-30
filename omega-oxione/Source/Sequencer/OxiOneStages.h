#pragma once

#include "Sequencer/OxiOnePattern.h"

namespace omega::oxione
{
// A SAGA's way through its stages, each as many steps long as its own setting says.
class Stages
{
public:
    static constexpr int most = 64;

    Stages (const Pattern& p, int luckOf) noexcept
        : steps (p.steps[0]), direction ((Direction) p.tracks[0].direction.get()), first (std::min (p.tracks[0].first(), most - 1)),
          length (std::min (p.tracks[0].length(), most - first)), voiceLuck (luckOf),
          round (roundOf (direction, length) * (direction == Direction::random ? 8 : direction == Direction::drunk ? 2 : 1)) // luck repeats itself, so that every place in the song can be worked out
    {
        for (int i = 0; i < round; ++i)
            all += stepsOf (i);
    }
    int stage (std::int64_t count) const noexcept { return first + stepAt (direction, count % round, length, voiceLuck); }
    int total() const noexcept { return all; } // of a round, in steps
    // The step at which the stage it comes to after count others begins.
    std::int64_t start (std::int64_t count) const noexcept
    {
        std::int64_t at = count / round * all;
        for (std::int64_t i = 0; i < count % round; ++i)
            at += stepsOf (i);
        return at;
    }
    // How many stages there have been when the one at a step begins.
    std::int64_t countAt (std::int64_t step) const noexcept
    {
        step = std::max<std::int64_t> (0, step);
        std::int64_t count = step / all * round;
        for (auto left = step % all; (left -= stepsOf (count)) >= 0;)
            ++count;
        return count;
    }

private:
    int stepsOf (std::int64_t count) const noexcept { return steps[(size_t) stage (count)].getSound().duration; }

    const std::array<Step, maxSteps>& steps;
    Direction direction;
    int first, length, voiceLuck, round, all = 0;
};
} // namespace omega::oxione
