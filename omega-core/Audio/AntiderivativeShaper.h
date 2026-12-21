#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace omega
{
// A static curve y = f(u) with first-order antiderivative anti-aliasing (Parker, Zavalishin and
// Le Bivic, DAFx-16): each output is the average of f between this input and the last, which
// removes much of the aliasing a sharp curve (a folder, a clipper) makes. f's antiderivative is
// kept as a table (the look-up-table form of the method), built once from f with Simpson's rule,
// so any curve can be used without working out its integral by hand. Outside the table's range
// the curve is taken as flat. Build off the audio thread; process is allocation-free.
template <int Points = 4096>
class AntiderivativeShaper
{
public:
    template <typename Curve>
    void build (Curve&& f, double range)
    {
        lo = -range;
        step = 2.0 * range / (double) (Points - 1);
        double integral = 0.0;
        for (int i = 0; i < Points; ++i)
        {
            const double u = lo + step * (double) i;
            curve[(size_t) i] = (double) f (u);
            if (i > 0)
            {
                const double mid = (double) f (u - 0.5 * step);
                integral += step / 6.0 * (curve[(size_t) i - 1] + 4.0 * mid + curve[(size_t) i]);
            }
            antiderivative[(size_t) i] = integral;
        }
        reset();
    }

    void reset() noexcept
    {
        previousInput = 0.0;
        previousIntegral = integralAt (0.0);
    }

    float process (float input) noexcept
    {
        const double u = (double) input;
        const double integral = integralAt (u);
        const double du = u - previousInput;

        // A tiny step divides noise by noise: there, use the curve at the midpoint instead.
        const double y = std::fabs (du) > 1.0e-5 ? (integral - previousIntegral) / du
                                                  : curveAt (0.5 * (u + previousInput));
        previousInput = u;
        previousIntegral = integral;
        return (float) y;
    }

    // The plain curve, interpolated from the table (no anti-aliasing).
    double curveAt (double u) const noexcept
    {
        const double x = std::clamp ((u - lo) / step, 0.0, (double) (Points - 1));
        const int i = std::min ((int) x, Points - 2);
        const double t = x - (double) i;
        return curve[(size_t) i] + (curve[(size_t) i + 1] - curve[(size_t) i]) * t;
    }

private:
    // The antiderivative between table points by cubic Hermite, using f itself as the exact slope.
    double integralAt (double u) const noexcept
    {
        const double hi = lo + step * (double) (Points - 1);
        if (u <= lo)
            return antiderivative.front() + curve.front() * (u - lo);
        if (u >= hi)
            return antiderivative.back() + curve.back() * (u - hi);

        const double x = (u - lo) / step;
        const int i = std::min ((int) x, Points - 2);
        const double t = x - (double) i, t2 = t * t, t3 = t2 * t;
        return (2.0 * t3 - 3.0 * t2 + 1.0) * antiderivative[(size_t) i]
               + (t3 - 2.0 * t2 + t) * step * curve[(size_t) i]
               + (-2.0 * t3 + 3.0 * t2) * antiderivative[(size_t) i + 1]
               + (t3 - t2) * step * curve[(size_t) i + 1];
    }

    std::array<double, Points> curve {}, antiderivative {};
    double lo = -1.0, step = 1.0, previousInput = 0.0, previousIntegral = 0.0;
};
} // namespace omega
