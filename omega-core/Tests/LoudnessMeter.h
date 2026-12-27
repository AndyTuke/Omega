#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace omega::test
{
// How loud something sounds, in LUFS, as broadcasters measure it (ITU-R BS.1770-4): the ear's own tone curve, then the
// average of 0.4 s stretches, leaving out the silences. Peaks say nothing of this: a click and a chord can peak alike.
// At 48 kHz only, the rate the standard's filters are given for.
class LoudnessMeter
{
public:
    static constexpr double sampleRate = 48000.0;

    void add (float left, float right) noexcept
    {
        const double l = sides[0].next (left), r = sides[1].next (right);
        sum += l * l + r * r;
        if (++count == stretch)
        {
            quarters.push_back (sum / stretch);
            sum = 0.0;
            count = 0;
        }
    }

    // -70 for silence.
    double lufs() const
    {
        std::vector<double> blocks; // 0.4 s each, a new one every 0.1 s
        for (size_t i = 3; i < quarters.size(); ++i)
            blocks.push_back ((quarters[i] + quarters[i - 1] + quarters[i - 2] + quarters[i - 3]) / 4.0);
        const double heard = average (blocks, powerOf (-70.0));
        return heard > 0.0 ? toLufs (average (blocks, heard * 0.1)) : -70.0;
    }

private:
    static double toLufs (double power) { return -0.691 + 10.0 * std::log10 (power); }
    static double powerOf (double lufs) { return std::pow (10.0, (lufs + 0.691) / 10.0); }
    static double average (const std::vector<double>& blocks, double over)
    {
        double total = 0.0;
        int n = 0;
        for (const double b : blocks)
            if (b > over)
            {
                total += b;
                ++n;
            }
        return n > 0 ? total / n : 0.0;
    }

    struct Biquad
    {
        double b0, b1, b2, a1, a2, z1 = 0.0, z2 = 0.0;
        double next (double x) noexcept
        {
            const double y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }
    };
    struct Ear
    {
        Biquad head { 1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, 0.73248077421585 };
        Biquad low { 1.0, -2.0, 1.0, -1.99004745483398, 0.99007225036621 };
        double next (double x) noexcept { return low.next (head.next (x)); }
    };

    static constexpr int stretch = 4800; // 0.1 s
    std::array<Ear, 2> sides;
    std::vector<double> quarters;
    double sum = 0.0;
    int count = 0;
};
} // namespace omega::test
