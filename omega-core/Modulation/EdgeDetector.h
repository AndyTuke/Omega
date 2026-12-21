#pragma once

namespace omega
{
// Turns a voltage into clean gate and trigger events. A Schmitt trigger: the input must rise
// above the high threshold to count as high and fall below the low one to count as low, so a
// noisy or slow signal doesn't chatter. Thresholds suit the 0 to +5 V (up to +10 V) signals
// the reference instruments use.
class EdgeDetector
{
public:
    static constexpr float highThreshold = 2.5f;
    static constexpr float lowThreshold = 1.0f;

    // Feed one sample; true only on the sample where the signal crosses up.
    bool process (float volts) noexcept
    {
        if (high)
        {
            if (volts < lowThreshold)
                high = false;
            return false;
        }

        if (volts > highThreshold)
        {
            high = true;
            return true;
        }
        return false;
    }

    bool isHigh() const noexcept { return high; }
    void reset() noexcept { high = false; }

private:
    bool high = false;
};
} // namespace omega
