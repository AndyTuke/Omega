#pragma once

#include <Audio/Smoother.h>

#include <array>
#include <cstddef>

namespace omega
{
// A whole panel of knobs, each gliding to its new position over a few milliseconds. The host's
// parameters arrive once per block, so used directly a moving knob is a staircase, heard as crackle.
// Read a knob that counts (a divider) or is sampled at one instant (a sequencer step's velocity) from
// the panel itself: a glide would pass through the values in between.
template <std::size_t Count>
class SmoothedKnobs
{
public:
    // Starts at the positions given, and takes the first targets after this at once too, so playback
    // begins at the panel's settings rather than gliding to them.
    void prepare (double sampleRate, const std::array<float, Count>& positions) noexcept
    {
        for (auto& s : smoothers)
            s.prepare (sampleRate);
        snapNext = true;
        setTargets (positions);
        snapNext = true;
    }

    void setTargets (const std::array<float, Count>& targets) noexcept
    {
        for (std::size_t i = 0; i < Count; ++i)
        {
            if (snapNext)
            {
                smoothers[i].snapTo (targets[i]);
                values[i] = targets[i];
            }
            else
                smoothers[i].setTarget (targets[i]);
        }
        snapNext = false;
    }

    // Move every knob on by one sample; the values stay readable until the next call.
    const std::array<float, Count>& next() noexcept
    {
        for (std::size_t i = 0; i < Count; ++i)
            values[i] = smoothers[i].next();
        return values;
    }

    float operator[] (std::size_t knob) const noexcept { return values[knob]; }

private:
    std::array<Smoother, Count> smoothers;
    std::array<float, Count> values {};
    bool snapNext = true;
};
} // namespace omega
