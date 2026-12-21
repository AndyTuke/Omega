#pragma once

#include <Audio/AntiderivativeShaper.h>

#include <cmath>

namespace omega::labyrinth
{
// The Labyrinth's voltage-controlled wavefolder (VCW). From what is known of the original (the manual,
// and owners' scope readings described in docs/labyrinth/design.md): it folds the wave back twice and
// then saturates rather than folding further; its folds are rounded, with no hard breakpoints; and
// even at zero fold the signal passing through it is gently coloured. So the curve is a mostly-sine
// fold (rounded corners) of the input after a soft limiter that stops it at the second fold's far
// peak. Anti-aliased with an antiderivative table, as folding makes many high harmonics.
class VcwFolder
{
public:
    static constexpr float roundness = 0.8f; // 0 a sharp triangle fold, 1 a pure sine fold

    VcwFolder()
    {
        shaper.build ([] (double u) { return curve (u); }, 64.0); // built once, off the audio thread
    }

    void setGain (float g) noexcept { gain = g; }
    void setBias (float b) noexcept { bias = b; }
    void reset() noexcept { shaper.reset(); }

    float process (float in) noexcept { return shaper.process (gain * in + bias); }

    static double curve (double u)
    {
        constexpr double halfPi = 1.5707963267948966;
        constexpr double limit = 5.0 * halfPi; // the second fold's far peak: two folds, then saturation
        const double v = limit * std::tanh (u / limit);
        const double sine = std::sin (v);
        const double triangle = std::asin (sine) / halfPi;
        return triangle + (sine - triangle) * (double) roundness;
    }

private:
    AntiderivativeShaper<4096> shaper;
    float gain = 1.0f, bias = 0.0f;
};
} // namespace omega::labyrinth
