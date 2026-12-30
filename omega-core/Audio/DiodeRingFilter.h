#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace omega
{
// The low pass of Korg's miniKORG 700S, as its small bass and poly machines of 2013 have it: a second-order Sallen-Key whose
// two resistors are a ring of diodes, so the current through them is the cutoff, with an amplifier whose feedback diodes
// clip it softly. It is inside the resonant loop, so a loud sound damps the ring and the ring never runs away. Component
// values from the service sheet of the bass machine. Volts in, volts out.
class DiodeRingFilter
{
public:
    DiodeRingFilter() noexcept : stage (stageTable()) {}

    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        reset();
    }
    void reset() noexcept { across = held = flowAcross = flowHeld = p = o = 0.0; }

    // hz: the corner. peak: the knob, 0 to 1; it whistles by itself near the top.
    float process (float in, double hz, float peak) noexcept
    {
        const double w = std::tan (3.141592653589793 * std::clamp (hz, 4.0, 0.42 * sampleRate) / sampleRate);
        const double a = w * cornerToTau;
        const double k = loopShare (peak), u = (double) in;

        // Backward from the sample before: two unknowns, the ring's rail p and its output o, by Newton's steps.
        for (int i = 0; i < 3; ++i)
        {
            const auto amp = stage.at (o);
            const double t1 = std::tanh ((u - p) / knee), t2 = std::tanh ((p - o) / knee);
            const double s1 = knee * t1, s2 = knee * t2, d1 = 1.0 - t1 * t1, d2 = 1.0 - t2 * t2;
            const double flow1 = s1 - s2 - 2.0 * p;
            const double e1 = 2.0 * (p - k * amp.value - across) - a * (flow1 + flowAcross), e2 = o - held - a * (s2 + flowHeld);
            const double j11 = 2.0 + a * (d1 + d2 + 2.0), j12 = -2.0 * k * amp.slope - a * d2, j21 = -a * d2, j22 = 1.0 + a * d2;
            const double det = j11 * j22 - j12 * j21;
            const double dp = (e1 * j22 - e2 * j12) / det, dO = (e2 * j11 - e1 * j21) / det;
            p -= dp;
            o -= dO;
            if (std::fabs (dp) + std::fabs (dO) < 1.0e-7)
                break;
        }
        o = std::clamp (o, -3.0, 3.0);
        p = std::clamp (p, -3.0, 3.0);
        const double out = stage.at (o).value;
        flowHeld = knee * std::tanh ((p - o) / knee);
        flowAcross = knee * std::tanh ((u - p) / knee) - flowHeld - 2.0 * p;
        across = p - k * out;
        held = o;
        return (float) out;
    }

    static constexpr float passGain = 11.0f / 3.0f; // of a quiet sound below the corner

private:
    static constexpr double knee = 0.048;        // volts across a diode at which it bends: twice the thermal voltage, nearly
    static constexpr double cornerToTau = 0.8164965809277261; // the loop's corner is at sqrt (3/2) of a diode and capacitor's own

    // What PEAK sends back: 10k, bent by 2.2k from its top, into 1.5k over 820 ohms.
    static double loopShare (float knob) noexcept
    {
        const double t = std::clamp ((double) knob, 0.0, 1.0);
        const double low = parallel (t * 10.0, 2.32), high = parallel ((1.0 - t) * 10.0, 2.2);
        return t <= 0.0 ? 0.0 : low / (low + high) * 0.82 / 2.32;
    }
    static double parallel (double a, double b) noexcept { return a * b / (a + b); }

    // The amplifier: eleven times, with a pair of diodes across its feedback resistor. Solved once, read from a table.
    class Stage
    {
    public:
        struct Point { double value, slope; };
        Stage() noexcept
        {
            double drop = 0.0;
            for (int i = 0; i <= size; ++i)
            {
                const double current = range * i / size / 10.0e3;
                for (int n = 0; n < 60; ++n)
                {
                    const double error = drop / 100.0e3 + 2.0 * leak * std::sinh (drop / bend) - current;
                    drop -= std::clamp (error / (1.0 / 100.0e3 + 2.0 * leak / bend * std::cosh (drop / bend)), -0.02, 0.02);
                }
                values[(std::size_t) i] = range * i / size + drop;
            }
        }
        Point at (double in) const noexcept
        {
            const double x = std::fabs (in) * size / range;
            const int i = std::min ((int) x, size - 1);
            const double step = values[(std::size_t) i + 1] - values[(std::size_t) i], v = values[(std::size_t) i] + (x - i) * step;
            return { in < 0.0 ? -v : v, step * size / range };
        }

    private:
        static constexpr int size = 2048;
        static constexpr double range = 1.0, leak = 2.5e-9, bend = 0.046;
        std::array<double, size + 1> values {};
    };
    static const Stage& stageTable() noexcept
    {
        static const Stage table;
        return table;
    }

    const Stage& stage;
    double sampleRate = 96000.0;
    double across = 0.0, held = 0.0, flowAcross = 0.0, flowHeld = 0.0, p = 0.0, o = 0.0;
};
} // namespace omega
