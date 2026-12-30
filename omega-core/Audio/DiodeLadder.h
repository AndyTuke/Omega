#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace omega
{
// The four-stage diode ladder of the small bass machines of 1981. Its stages load each other, so it closes more gradually
// than a transistor ladder, and its first capacitor is half the others'. What it sends back to its input goes through a
// capacitor, which is why a low note keeps its weight while it whistles higher up. The feedback is solved within the
// sample, so it stays in tune at any setting (lesson A13).
class DiodeLadder
{
public:
    static constexpr double feedbackCorner = 60.0; // hertz

    void prepare (double newSampleRate, double corner = feedbackCorner) noexcept
    {
        sampleRate = newSampleRate;
        slowShare = 1.0 - std::exp (-6.283185307179586 * corner / sampleRate);
        reset();
    }
    void reset() noexcept { state.fill (0.0); driven = slow = 0.0; }

    // One sample. cutoffHz is where it rings; resonance 0 to 1, where 1 is the edge of ringing by itself.
    float process (float in, double cutoffHz, double resonance) noexcept
    {
        const double g = std::tan (3.141592653589793 * std::clamp (cutoffHz * stageSpeed, 1.0, 0.45 * sampleRate) / sampleRate);
        const double k = edge * resonance;

        // Each stage as a + b * the one before it, from the last back to the first.
        const double d4 = 1.0 / (1.0 + 2.0 * g), p4 = d4 * state[3], q4 = d4 * g;
        const double d3 = 1.0 / (1.0 + 2.0 * g - g * q4), p3 = d3 * (state[2] + g * p4), q3 = d3 * g;
        const double d2 = 1.0 / (1.0 + 2.0 * g - g * q3), p2 = d2 * (state[1] + g * p3), q2 = d2 * g;
        const double d1 = 1.0 / (1.0 + 2.0 * g - 2.0 * g * q2), p1 = d1 * (state[0] + 2.0 * g * p2), q1 = d1 * 2.0 * g;

        const double held = p4 + q4 * (p3 + q3 * (p2 + q2 * p1)), through = q4 * q3 * q2 * q1;
        const double wanted = (double) in - k * (held - slow), loop = k * through;
        for (int i = 0; i < 4; ++i) // Newton's method for driven = wanted - loop * tanh (driven)
        {
            const double t = std::tanh (driven), error = driven + loop * t - wanted;
            driven -= error / (1.0 + loop * (1.0 - t * t));
            if (std::fabs (error) < 1.0e-6)
                break;
        }
        const double y1 = p1 + q1 * std::tanh (driven), y2 = p2 + q2 * y1, y3 = p3 + q3 * y2, y4 = p4 + q4 * y3;
        state = { 2.0 * y1 - state[0], 2.0 * y2 - state[1], 2.0 * y3 - state[2], 2.0 * y4 - state[3] };
        slow += slowShare * (y4 - slow);
        return (float) y4;
    }

    // Where the four stages together turn the sound right round, so that feedback rings, against one stage's own corner; and
    // the feedback that takes. Worked out from the circuit's arithmetic; the tests hold them to it.
    static constexpr double stageSpeed = 0.7071067811865476, edge = 17.0;

private:
    double sampleRate = 96000.0, driven = 0.0, slow = 0.0, slowShare = 0.01;
    std::array<double, 4> state {};
};
} // namespace omega
