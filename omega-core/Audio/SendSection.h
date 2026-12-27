#pragma once

#include <Audio/LadderFilter.h>
#include <Audio/Smoother.h>
#include <Audio/StereoSample.h>
#include <Audio/TransientShaper.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace omega
{
// A drum machine's wave designer and filter, for the drums sent there: the start and the tail of each hit made stronger or
// weaker, then a four-stage low or high pass that is faded in and out by its switch.
class SendSection
{
public:
    void prepare (double sampleRate, bool filterOn, bool highPass) noexcept
    {
        shaper.prepare (sampleRate);
        for (auto& f : filters)
        {
            f.prepare (sampleRate);
            f.setDrive (0.5f);
        }
        amount.prepare (sampleRate);
        amount.snapTo (filterOn ? 1.0f : 0.0f);
        high.prepare (sampleRate);
        high.snapTo (highPass ? 1.0f : 0.0f);
        peak = 0.0f;
        fall = (float) std::exp (-1.0 / (0.15 * sampleRate));
    }

    void set (bool filterOn, bool highPass) noexcept
    {
        amount.setTarget (filterOn ? 1.0f : 0.0f);
        high.setTarget (highPass ? 1.0f : 0.0f);
    }

    // attack and sustain -1 to +1, resonance 0 to 1.
    StereoSample process (StereoSample in, float attack, float sustain, double cutoffHz, float resonance) noexcept
    {
        const float size = std::max (std::fabs (in.left), std::fabs (in.right));
        peak = std::max (size, peak * fall);
        in = in * shaper.gainFor (size, attack, sustain);

        const float wet = amount.next(), top = high.next();
        if (wet < 1.0e-5f)
            return in;
        const auto filtered = [&] (LadderFilter& f, float v)
        {
            f.setCutoff (cutoffHz);
            f.setResonance (0.98f * resonance);
            const float low = f.process (v);
            return v + wet * (low + top * (f.highPass() - low) - v);
        };
        return { filtered (filters[0], in.left), filtered (filters[1], in.right) };
    }

    float level() const noexcept { return peak; } // of what comes in, for a signal light

private:
    TransientShaper shaper;
    std::array<LadderFilter, 2> filters;
    Smoother amount, high;
    float peak = 0.0f, fall = 0.999f;
};
} // namespace omega
