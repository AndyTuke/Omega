#pragma once

#include <algorithm>
#include <cmath>

namespace omega::sds3
{
// Turns whatever is at a MIC jack into hits: a drum microphone's signal or another instrument's
// trigger. A hit starts when the level first rises past a threshold; its loudest point over the next
// millisecond is how hard it was. Then nothing until the level has fallen away again.
class MicTrigger
{
public:
    void prepare (double sampleRate) noexcept
    {
        fall = (float) std::exp (-1.0 / (0.015 * sampleRate));
        lookSamples = (int) (0.001 * sampleRate);
        reset();
    }

    void reset() noexcept { envelope = loudest = 0.0f; looking = 0; armed = true; }

    // Volts in, already multiplied by the sensitivity; returns the velocity (0 to 1) of a hit, else 0.
    float process (float volts) noexcept
    {
        const float level = std::fabs (volts) / 5.0f;
        envelope = std::max (level, envelope * fall);
        if (looking > 0)
        {
            loudest = std::max (loudest, level);
            return --looking == 0 ? std::min (loudest, 1.0f) : 0.0f;
        }
        if (armed && level > threshold)
        {
            armed = false;
            loudest = level;
            looking = lookSamples;
        }
        else if (envelope < threshold * 0.5f)
            armed = true;
        return 0.0f;
    }

    // The sensitivity knob's gain: a 5 V trigger plays at full from its middle up.
    static float gain (float sensitivity) noexcept { return std::exp2 ((sensitivity - 0.5f) * 10.0f); }

private:
    static constexpr float threshold = 0.08f;
    float envelope = 0.0f, loudest = 0.0f, fall = 0.999f;
    int looking = 0, lookSamples = 96;
    bool armed = true;
};
} // namespace omega::sds3
