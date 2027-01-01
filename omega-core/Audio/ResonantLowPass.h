#pragma once

#include <cmath>

namespace omega
{
// Two poles of low pass with a given Q: one stage of a fixed analogue filter. Exact at its corner at any sample rate.
class ResonantLowPass
{
public:
    void set (double hz, double q, double sampleRate) noexcept
    {
        const double g = std::tan (3.141592653589793 * std::fmin (hz, 0.49 * sampleRate) / sampleRate), k = 1.0 / q;
        a1 = 1.0 / (1.0 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    void reset() noexcept { band = low = 0.0; }

    // The usual op-amp stage: two resistors, and two capacitors, of which the first leads back from the output.
    struct Corner { double hz, q; };
    static Corner sallenKey (double ohms1, double ohms2, double farads1, double farads2) noexcept
    {
        const double both = std::sqrt (ohms1 * ohms2 * farads1 * farads2);
        return { 1.0 / (6.283185307179586 * both), both / (farads2 * (ohms1 + ohms2)) };
    }

    double process (double in) noexcept
    {
        const double v3 = in - low, v1 = a1 * band + a2 * v3, v2 = low + a2 * band + a3 * v3;
        band = 2.0 * v1 - band;
        low = 2.0 * v2 - low;
        return v2;
    }

private:
    double a1 = 1.0, a2 = 0.0, a3 = 0.0, band = 0.0, low = 0.0;
};
} // namespace omega
