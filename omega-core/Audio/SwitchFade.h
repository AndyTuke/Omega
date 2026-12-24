#pragma once

#include <algorithm>

namespace omega
{
// An on/off switch as a fade: 0 is off, 1 is on, and a flip moves between them over a few
// milliseconds, so what it chooses between can crossfade instead of clicking.
class SwitchFade
{
public:
    // The first position after this is taken at once, so playback never starts with a fade.
    void prepare (double sampleRate, double seconds = 0.005) noexcept
    {
        step = (float) (1.0 / (seconds * sampleRate));
        value = 0.0f;
        snapNext = true;
    }

    // Start from off, so the first position on fades in.
    void startFromOff() noexcept { value = 0.0f; snapNext = false; }

    // One sample: the switch's position in, how far the fade has got out.
    float next (bool on) noexcept
    {
        if (snapNext)
            value = on ? 1.0f : 0.0f;
        else
            value = on ? std::min (1.0f, value + step) : std::max (0.0f, value - step);
        snapNext = false;
        return value;
    }

    bool isOff() const noexcept { return value <= 0.0f; }

private:
    float value = 0.0f, step = 0.01f;
    bool snapNext = true;
};
} // namespace omega
