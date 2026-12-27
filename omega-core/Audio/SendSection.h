#pragma once

#include <Audio/LadderFilter.h>
#include <Audio/Smoother.h>
#include <Audio/StateVariableFilter.h>
#include <Audio/StereoSample.h>
#include <Audio/TransientShaper.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace omega
{
// 12 dB per octave, low or high, in LadderFilter's words. The cutoff glides in octaves: a gentle slope lets more of a leap through.
class TwoPoleFilter
{
public:
    void prepare (double sampleRate) noexcept
    {
        filter.prepare (sampleRate);
        step = 1.0f - (float) std::exp (-1.0 / (0.008 * sampleRate));
        octave = -1.0f;
        high = 0.0f;
    }
    void setDrive (float amount) noexcept { filter.setSaturation (1.0f / amount); }
    void setCutoff (double hz) noexcept
    {
        const float wanted = (float) std::log2 (std::max (hz, 5.0));
        if (std::fabs (wanted - octave) < 1.0e-4f)
            return;
        octave = octave < 0.0f ? wanted : octave + step * (wanted - octave);
        filter.setCutoff (std::exp2 ((double) octave));
    }
    void setResonance (float amount) noexcept { filter.setResonance (amount); }
    float process (float in) noexcept
    {
        const auto out = filter.process (in);
        high = out.high;
        return out.low;
    }
    float highPass() const noexcept { return high; } // of the last sample

private:
    StateVariableFilter filter;
    float octave = -1.0f, step = 0.01f; // octave: of the cutoff, below 0 before the first
    float high = 0.0f;
};

// A drum machine's wave designer and filter, for the drums sent there: the start and the tail of each hit made stronger or
// weaker, then a low or high pass that is faded in and out by its switch.
template <typename Filter>
class SendSectionOf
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
        const auto filtered = [&] (Filter& f, float v)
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
    std::array<Filter, 2> filters;
    Smoother amount, high;
    float peak = 0.0f, fall = 0.999f;
};

using SendSection = SendSectionOf<LadderFilter>; // 24 dB per octave
} // namespace omega
