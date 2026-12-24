#pragma once

#include <algorithm>
#include <cmath>

// The family's retrigger check: how loud is the click when a note starts over one still sounding?
// Play a dark, low note, so that anything above 2 kHz is the click and not the note.
namespace omega::tests
{
// A steep high-pass at 2 kHz (fourth-order Butterworth).
class ClickFilter
{
public:
    explicit ClickFilter (double sampleRate)
    {
        const double w = 6.283185307179586 * 2000.0 / sampleRate, c = std::cos (w);
        const double q[2] = { 0.5411961, 1.3065630 };
        for (int i = 0; i < 2; ++i)
        {
            const double alpha = std::sin (w) / (2.0 * q[i]), a0 = 1.0 + alpha;
            b[i] = (1.0 + c) / 2.0 / a0;
            a1[i] = -2.0 * c / a0;
            a2[i] = (1.0 - alpha) / a0;
        }
    }

    double process (double x)
    {
        for (int i = 0; i < 2; ++i)
        {
            const double y = b[i] * x + z1[i];
            z1[i] = -2.0 * b[i] * x - a1[i] * y + z2[i];
            z2[i] = b[i] * x - a2[i] * y;
            x = y;
        }
        return x;
    }

private:
    double b[2], a1[2], a2[2], z1[2] = {}, z2[2] = {};
};

// Retriggers a sounding note many times, at uneven gaps so it lands on different points of the wave
// and at different levels, and returns the loudest click in dB below the note's own peak.
// `tick` gives one engine sample; `trigger` starts a note. Trigger must not run the engine itself: the
// samples it swallowed would be heard as a click.
template <typename Tick, typename Trigger>
double retriggerClickDb (double sampleRate, Tick&& tick, Trigger&& trigger)
{
    ClickFilter filter (sampleRate);
    double click = 0.0, peak = 1.0e-9;
    trigger();
    for (int i = 0; i < (int) (0.3 * sampleRate); ++i)
        filter.process (tick()); // the first note and the filter settle
    for (int hit = 0; hit < 24; ++hit)
    {
        trigger();
        const int gap = (int) ((0.05 + 0.0137 * (hit % 7)) * sampleRate) + 131 * hit;
        for (int i = 0; i < gap; ++i)
        {
            const double x = tick();
            peak = std::max (peak, std::fabs (x));
            click = std::max (click, std::fabs (filter.process (x)));
        }
    }
    return 20.0 * std::log10 (click / peak + 1.0e-12);
}
} // namespace omega::tests
