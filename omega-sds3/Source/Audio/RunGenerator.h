#pragma once

#include <algorithm>
#include <cmath>

namespace omega::sds3
{
// RUN: the first hit starts a voltage falling, and every hit until RUN TIME is up samples it, so a fill
// steps down in pitch however it is played. The first hit after that starts from the top again. One
// voltage is shared by every channel, so the run carries on from drum to drum.
class RunGenerator
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        slew = (float) (1.0 - std::exp (-3.0 / (0.001 * sampleRate)));
        now = target = 0.0f;
        progress = 1.0;
        setSeconds (1.0);
    }

    void setSeconds (double seconds) noexcept { step = 1.0 / (seconds * sampleRate); }

    void hit() noexcept
    {
        if (progress >= 1.0)
            progress = 0.0;
        target = (float) (2.0 * std::exp2 (-progress) - 1.0); // a charging capacitor: 1 falling to 0
    }

    // The voltage held now. It takes a millisecond to move, so a drum still sounding does not click.
    float next() noexcept
    {
        progress = std::min (progress + step, 1.0);
        return now += slew * (target - now);
    }

    float value() const noexcept { return now; }

private:
    double sampleRate = 96000.0, progress = 1.0, step = 1.0e-5;
    float now = 0.0f, target = 0.0f, slew = 0.03f;
};
} // namespace omega::sds3
