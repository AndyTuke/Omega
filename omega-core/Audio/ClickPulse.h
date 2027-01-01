#pragma once

#include <cmath>

namespace omega
{
// A metronome's pulse: half a sine wave, about a millisecond long.
class ClickPulse
{
public:
    void prepare (double sampleRate, double seconds) noexcept
    {
        samples = (int) (seconds * sampleRate);
        left = 0;
    }
    void start (float newLevel = 1.0f) noexcept
    {
        left = samples;
        level = newLevel;
    }
    float next() noexcept { return left > 0 ? level * std::sin (3.1415927f * (float) left-- / (float) samples) : 0.0f; }

private:
    int samples = 96, left = 0;
    float level = 1.0f;
};
} // namespace omega
