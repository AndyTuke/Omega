#pragma once

#include <cmath>

namespace omega
{
// A saw, a triangle and a pulse from one phase, all at once, with hard sync that does not alias: every jump, whether the wave's own or
// one that another oscillator forces, is placed between samples where it really falls and smoothed over the two beside it.
// That needs to look one sample ahead, so everything comes one sample late.
class SyncOscillator
{
public:
    void prepare (double newSampleRate) noexcept { sampleRate = newSampleRate; reset(); }
    void reset() noexcept { phase = 0.0; high = true; saw = pulse = triangle = sawNext = pulseNext = triangleNext = 0.0f; wrappedAt = -1.0; }

    // Moves on by one sample. width: the share of the cycle spent high; at 0 and 1 the pulse is only a steady voltage.
    // syncAt: where in this sample another oscillator starts this one over, from 0 to 1; below 0 for nowhere.
    void next (double hz, double width, double syncAt = -1.0) noexcept
    {
        const double step = std::fmin (std::fabs (hz) / sampleRate, 0.49);
        saw = sawNext;
        pulse = pulseNext;
        triangle = triangleNext;
        sawNext = pulseNext = triangleNext = 0.0f;
        wrappedAt = -1.0;
        if (syncAt >= 0.0)
        {
            run (step, width, 0.0, syncAt);
            jump (syncAt, -2.0 * phase, (width > 0.0 ? 1.0 : -1.0) - (high ? 1.0 : -1.0), -1.0 - triangleAt (phase));
            phase = 0.0;
            high = width > 0.0;
            run (step, width, syncAt, 1.0);
        }
        else
            run (step, width, 0.0, 1.0);
        sawNext += (float) (2.0 * phase - 1.0);
        pulseNext += high ? 1.0f : -1.0f;
        triangleNext += (float) triangleAt (phase);
    }
    float getSaw() const noexcept { return saw; }
    float getPulse() const noexcept { return pulse; }
    float getTriangle() const noexcept { return triangle; }
    double getWrap() const noexcept { return wrappedAt; } // where in the last sample its own cycle ended, or below 0: for syncing another

private:
    static double triangleAt (double p) noexcept { return 1.0 - 4.0 * std::fabs (p - 0.5); }
    void run (double step, double width, double from, double to) noexcept
    {
        double at = from;
        for (int events = 0; events < 4; ++events)
        {
            if (high && phase >= width) // its edge, or the width has moved past it
            {
                jump (at, 0.0, -2.0);
                high = false;
            }
            const double edge = high && width < 1.0 ? width : 1.0, there = phase + step * (to - at);
            if (there < edge || step <= 0.0)
            {
                phase = there;
                return;
            }
            at += (edge - phase) / step;
            phase = edge;
            if (edge >= 1.0)
            {
                const bool starts = width > 0.0;
                jump (at, -2.0, (starts ? 1.0 : -1.0) - (high ? 1.0 : -1.0));
                phase = 0.0;
                high = starts;
                wrappedAt = at;
            }
        }
    }
    // A jump `at` between the sample just finished and the one being made: half a smooth step before it, half after.
    void jump (double at, double sawBy, double pulseBy, double triangleBy = 0.0) noexcept
    {
        const double before = 0.5 * (1.0 - at) * (1.0 - at), after = -0.5 * at * at;
        saw += (float) (sawBy * before);
        pulse += (float) (pulseBy * before);
        sawNext += (float) (sawBy * after);
        pulseNext += (float) (pulseBy * after);
        triangle += (float) (triangleBy * before);
        triangleNext += (float) (triangleBy * after);
    }

    double sampleRate = 96000.0, phase = 0.0, wrappedAt = -1.0;
    bool high = true;
    float saw = 0.0f, pulse = 0.0f, triangle = 0.0f, sawNext = 0.0f, pulseNext = 0.0f, triangleNext = 0.0f;
};
} // namespace omega
