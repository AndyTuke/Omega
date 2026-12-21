#pragma once

#include <Sequencer/Random.h>

#include <cmath>
#include <cstdint>

namespace omega
{
// Slow pitch wander, as an analogue oscillator's tuning drifts with temperature: a smooth glide to
// a new random offset every one to three seconds, never further than the depth. Output in octaves,
// to add to a pitch. Give each oscillator its own seed so they drift apart from one another.
class Drift
{
public:
    void prepare (double sampleRate, std::uint32_t seed) noexcept
    {
        rate = sampleRate;
        rng.setState (seed == 0 ? 1u : seed);
        from = to = 0.0;
        startSegment();
    }

    void setDepthCents (double cents) noexcept { depthOctaves = cents / 1200.0; }

    float next() noexcept
    {
        if (++position >= length)
            startSegment();
        const double t = (double) position / (double) length;
        return (float) (from + (to - from) * (0.5 - 0.5 * std::cos (3.141592653589793 * t)));
    }

private:
    void startSegment() noexcept
    {
        from = to;
        to = (double) rng.nextBipolar() * depthOctaves;
        length = std::max (1, (int) (rate * (1.0 + 2.0 * (double) rng.nextUnit())));
        position = 0;
    }

    Random rng;
    double rate = 48000.0, depthOctaves = 3.0 / 1200.0, from = 0.0, to = 0.0;
    int length = 1, position = 0;
};
} // namespace omega
