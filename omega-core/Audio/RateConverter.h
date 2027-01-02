#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace omega
{
// Brings a sound made at a lower rate of its own up to the engine's, as a good converter does: nothing of its mirror image is
// left. Before each next(), push frames for as long as it needs them; more at once may be pushed, up to maxAhead.
template <size_t channels>
class RateConverter
{
public:
    using Frame = std::array<float, channels>;
    static constexpr int maxAhead = 16;

    void prepare (double sourceRate, double engineRate) noexcept
    {
        for (auto& h : history)
            h.fill (0.0f);
        written = 0;
        ahead = 0.0;
        step = sourceRate / engineRate;

        // A windowed sinc (Kaiser), flat over what we hear and 80 dB down where the mirror image begins.
        constexpr double pi = 3.141592653589793, beta = 8.0;
        const auto bessel = [] (double x) { double sum = 1.0, term = 1.0; for (int k = 1; k < 30; ++k) { term *= (x / (2.0 * k)) * (x / (2.0 * k)); sum += term; } return sum; };
        for (int phase = 0; phase <= phases; ++phase)
        {
            double sum = 0.0;
            auto& row = kernel[(size_t) phase];
            for (int t = 0; t < taps; ++t)
            {
                const double x = (double) t - (taps / 2 - 1) - (double) phase / phases, across = x / (taps / 2);
                const double window = std::fabs (across) >= 1.0 ? 0.0 : bessel (beta * std::sqrt (1.0 - across * across)) / bessel (beta);
                const double sinc = std::fabs (x) < 1.0e-9 ? 1.0 : std::sin (pi * x) / (pi * x);
                row[(size_t) t] = (float) (sinc * window);
                sum += sinc * window;
            }
            for (auto& v : row)
                v = (float) (v / sum);
        }
    }

    bool needsInput() const noexcept { return ahead < 1.0; }
    void push (const Frame& frame) noexcept
    {
        for (size_t c = 0; c < channels; ++c)
            history[c][(size_t) written] = history[c][(size_t) (written + historySize)] = frame[c];
        written = (written + 1) % historySize;
        ahead += 1.0;
    }

    void skip() noexcept { ahead -= step; } // in place of next(), when nobody listens
    Frame next() noexcept
    {
        ahead -= step;
        // The reading place is `ahead` samples behind the newest one, and the kernel reaches half its length either side.
        const double place = (double) (written + 2 * historySize - taps) - ahead;
        const auto whole = (int) std::floor (place);
        const double part = (place - whole) * phases;
        const auto row = (size_t) part;
        const float between = (float) (part - (double) row);
        const auto start = (size_t) (whole % historySize);
        const auto &a = kernel[row], &b = kernel[row + 1];
        Frame out {};
        for (size_t t = 0; t < taps; ++t)
        {
            const float weight = a[t] + between * (b[t] - a[t]);
            for (size_t c = 0; c < channels; ++c)
                out[c] += weight * history[c][start + t];
        }
        return out;
    }

private:
    static constexpr int taps = 32, phases = 256, historySize = 64;
    static_assert (historySize >= taps + 2 * maxAhead);
    // The last samples, twice over so that any run of them is in one piece; and a low-pass for reading between them.
    std::array<std::array<float, 2 * historySize>, channels> history {};
    std::array<std::array<float, taps>, phases + 1> kernel {};
    int written = 0;                // the next place in history
    double ahead = 0.0, step = 0.5; // how many samples are there beyond the reading place; how far that moves
};
} // namespace omega
