#pragma once

#include <algorithm>
#include <cmath>
#include <numbers>

namespace omega
{
// Small filters the insert effects are made of. Each is one side of the sound.

// A state variable filter that may be retuned while it plays (Zavalishin's form, after A. Simper, Cytomic 2013): low, band and
// high at once, or one band of an equaliser, which at 0 dB lets the sound through untouched.
struct TunableFilter
{
    void clear() noexcept { s1 = s2 = 0.0f; }

    void tune (double hz, double q, double rate) noexcept { set (frequency (hz, rate), 1.0 / q); }
    void bell (double hz, double q, double dB, double rate) noexcept
    {
        const double a = std::pow (10.0, dB / 40.0);
        set (frequency (hz, rate), 1.0 / (q * a));
        mix (1.0, (a * a - 1.0) / (q * a), 0.0);
    }
    void lowShelf (double hz, double q, double dB, double rate) noexcept
    {
        const double a = std::pow (10.0, dB / 40.0);
        set (frequency (hz, rate) / std::sqrt (a), 1.0 / q);
        mix (1.0, (a - 1.0) / q, a * a - 1.0);
    }
    void highShelf (double hz, double q, double dB, double rate) noexcept
    {
        const double a = std::pow (10.0, dB / 40.0);
        set (frequency (hz, rate) * std::sqrt (a), 1.0 / q);
        mix (a * a, (1.0 - a) * a / q, 1.0 - a * a);
    }

    struct Bands { float low, band, high; }; // band: 1 / k at its peak
    Bands split (float x) noexcept
    {
        const float v3 = x - s2;
        const float v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
        s1 = 2.0f * v1 - s1;
        s2 = 2.0f * v2 - s2;
        return { v2, v1, x - k * v1 - v2 };
    }
    float bandAtUnity (float x) noexcept { return k * split (x).band; }
    float equalise (float x) noexcept
    {
        const auto b = split (x);
        return m0 * x + m1 * b.band + m2 * b.low;
    }

private:
    static double frequency (double hz, double rate) noexcept { return std::tan (std::numbers::pi * std::clamp (hz / rate, 1.0e-5, 0.47)); }
    void set (double g, double damping) noexcept
    {
        const double a = 1.0 / (1.0 + g * (g + damping));
        k = (float) damping;
        a1 = (float) a;
        a2 = (float) (g * a);
        a3 = (float) (g * g * a);
    }
    void mix (double x, double band, double low) noexcept { m0 = (float) x, m1 = (float) band, m2 = (float) low; }

    float k = 1.0f, a1 = 1.0f, a2 = 0.0f, a3 = 0.0f, m0 = 1.0f, m1 = 0.0f, m2 = 0.0f, s1 = 0.0f, s2 = 0.0f;
};

// A gentle low-pass for a tone knob: 6 dB an octave, out of the way at the top of the knob.
struct ToneFilter
{
    void clear() noexcept { value = 0.0f; }
    void tune (double hz, double rate) noexcept { step = hz >= 19000.0 ? 1.0f : (float) (1.0 - std::exp (-2.0 * std::numbers::pi * hz / rate)); }
    float process (float x) noexcept { return value += step * (x - value); }
    float value = 0.0f, step = 1.0f;
};

// Twice the sample rate for a curve that would otherwise alias: two samples up, two down, flat to 0.2 of the double rate and
// 69 dB down from 0.255 of it, with a delay of under three samples. A half-band filter as two chains of all-pass filters
// (the polyphase form; Valenzuela and Constantinides 1983, coefficients from musicdsp.org's "Polyphase Filters").
class DoubleRate
{
public:
    void clear() noexcept { up1 = {}, up2 = {}, down1 = {}, down2 = {}; }

    // curve is called twice, in order, with a sample at the double rate.
    template <class Curve>
    float process (float x, Curve&& curve) noexcept
    {
        const float first = curve (up1.run (x, a)), second = curve (up2.run (x, b));
        return 0.5f * (down1.run (second, a) + down2.run (first, b));
    }

private:
    static constexpr float a[4] = { 0.0771150798f, 0.4820706251f, 0.7968204713f, 0.9412514278f };
    static constexpr float b[4] = { 0.2659685265f, 0.6651041533f, 0.8841015086f, 0.9820054142f };
    struct Chain
    {
        float before[5] {}; // the last value into each stage, and out of the last
        float run (float x, const float (&c)[4]) noexcept
        {
            for (int i = 0; i < 4; ++i)
            {
                const float y = c[i] * (x - before[i + 1]) + before[i];
                before[i] = x;
                x = y;
            }
            before[4] = x;
            return x;
        }
    };
    Chain up1, up2, down1, down2;
};

// tanh, averaged from each sample to the next instead of taken at it, which keeps most of what it would alias away
// (antiderivative anti-aliasing: Parker, Zavalishin, Le Bivic 2016).
struct SmoothTanh
{
    void clear (float resting = 0.0f) noexcept { before = resting; }
    float process (float x) noexcept
    {
        const double step = (double) x - (double) before;
        const double y = std::abs (step) < 1.0e-5 ? std::tanh (0.5 * ((double) x + before)) : (area (x) - area (before)) / step;
        before = x;
        return (float) y;
    }

private:
    static double area (double x) noexcept // log cosh, in a form that cannot overflow
    {
        const double m = std::abs (x);
        return m > 12.0 ? m - std::numbers::ln2 : std::log (std::cosh (x));
    }
    float before = 0.0f;
};
} // namespace omega
