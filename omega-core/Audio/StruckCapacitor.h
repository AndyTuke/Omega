#pragma once

#include <Audio/CornerRounder.h>

#include <algorithm>
#include <cmath>

namespace omega
{
// The envelope of an electronic drum: a hit charges a capacitor and a resistor empties it. A hit only
// ever tops it up, so a soft one during a loud one's tail leaves the tail as it was.
class StruckCapacitor
{
public:
    void prepare (double newSampleRate, double fullChargeSeconds) noexcept
    {
        sampleRate = newSampleRate;
        chargeStep = (float) (1.0 / (fullChargeSeconds * sampleRate));
        rounder.prepare (sampleRate);
        level = target = 0.0f;
        charging = false;
    }

    // How long the level takes to fall to 37% (one time constant).
    void setTimeConstant (double seconds) noexcept { keep = (float) std::exp (-1.0 / (seconds * sampleRate)); }

    void hit (float strength) noexcept
    {
        target = std::clamp (strength, 0.0f, 1.0f);
        charging = target > level;
    }

    bool isRising() const noexcept { return charging; }

    float next() noexcept
    {
        if (charging)
        {
            level = std::min (level + chargeStep, target);
            charging = level < target;
        }
        else if ((level *= keep) < 1.0e-5f)
            level = 0.0f;
        return rounder.process (level);
    }

private:
    CornerRounder rounder;
    double sampleRate = 96000.0;
    float level = 0.0f, target = 0.0f, chargeStep = 0.01f, keep = 0.999f;
    bool charging = false;
};
} // namespace omega
