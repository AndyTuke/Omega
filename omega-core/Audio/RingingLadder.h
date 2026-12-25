#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace omega
{
// A transistor ladder low-pass meant to be played as an oscillator: past the point where its feedback
// makes it ring it gives a rounded sine that stays in tune over the whole audio range. It gets there by
// solving the feedback within the sample, where LadderFilter's comes a sample late; that one has the
// truer sound as a filter. Only the input pair saturates, which is what holds the ringing steady.
class RingingLadder
{
public:
    static constexpr float edge = 4.0f; // the feedback at which it starts to ring

    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        reset();
    }

    void reset() noexcept { state.fill (0.0); driven = 0.0; }

    // One sample at a cutoff in hertz, which is also the pitch it rings at. Ringing hard, it swings about +/-0.32.
    float process (float in, double cutoffHz, float feedback) noexcept
    {
        const double g = std::tan (3.141592653589793 * std::clamp (cutoffHz, 1.0, 0.45 * sampleRate) / sampleRate);
        const double a = g / (1.0 + g), rest = 1.0 - a;

        // The output is loop * the input stage's current + what the capacitors already hold.
        const double held = rest * (state[3] + a * (state[2] + a * (state[1] + a * state[0])));
        const double loop = (double) feedback * a * a * a * a;
        const double wanted = (double) in - (double) feedback * held;
        for (int i = 0; i < 4; ++i) // Newton's method for driven = wanted - loop * tanh (driven)
        {
            const double t = std::tanh (driven);
            const double error = driven + loop * t - wanted;
            driven -= error / (1.0 + loop * (1.0 - t * t));
            if (std::fabs (error) < 1.0e-6)
                break;
        }

        double y = std::tanh (driven);
        for (auto& s : state)
        {
            const double v = a * (y - s);
            y = v + s;
            s = y + v;
        }
        return (float) y;
    }

private:
    double sampleRate = 96000.0, driven = 0.0;
    std::array<double, 4> state {};
};
} // namespace omega
