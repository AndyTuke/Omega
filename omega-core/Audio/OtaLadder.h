#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace omega
{
// The four-stage low-pass of Roland's synthesizers of the early eighties: four equal stages, each a transconductance
// amplifier and a capacitor, and a feedback that two diodes hold in. Signals are far too small to bend a stage, so the
// stages are straight and all its character is in those diodes: resonance squashes, and the whistle keeps its level. The
// feedback is solved within the sample, so the whistle is in tune over the whole range.
class OtaLadder
{
public:
    static constexpr float edge = 4.0f; // the feedback at which it starts to whistle

    void prepare (double newSampleRate) noexcept { sampleRate = newSampleRate; reset(); }
    void reset() noexcept { state.fill (0.0); last = 0.0; }

    // One sample. limit: the level the diodes hold the feedback to, in the units of the input.
    float process (float in, double cutoffHz, float feedback, float limit) noexcept
    {
        const double g = std::tan (3.141592653589793 * std::clamp (cutoffHz, 1.0, 0.45 * sampleRate) / sampleRate);
        const double a = g / (1.0 + g), rest = 1.0 - a;
        const double held = rest * (state[3] + a * (state[2] + a * (state[1] + a * state[0])));
        const double straight = a * a * a * a, hold = (double) limit, k = (double) feedback;

        // Newton's method for out = straight * (in - hold * tanh (k * out / hold)) + held, from the last answer.
        double out = last;
        for (int i = 0; i < 6; ++i)
        {
            const double t = std::tanh (k * out / hold);
            const double error = out - straight * ((double) in - hold * t) - held;
            out -= error / (1.0 + straight * k * (1.0 - t * t));
            if (std::fabs (error) < 1.0e-7)
                break;
        }
        last = out;

        double y = (double) in - hold * std::tanh (k * out / hold);
        for (auto& s : state)
        {
            const double v = a * (y - s);
            y = v + s;
            s = y + v;
        }
        return (float) y;
    }

private:
    double sampleRate = 96000.0, last = 0.0;
    std::array<double, 4> state {};
};
} // namespace omega
