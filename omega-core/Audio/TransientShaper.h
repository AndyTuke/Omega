#pragma once

#include <algorithm>
#include <cmath>

namespace omega
{
// Makes the attack of each hit harder or softer, and what rings after it longer or shorter, whatever the level: two
// followers of the signal are compared, not a threshold. Where a quick one runs ahead of a slow one a hit is beginning;
// where one that lets go slowly stays above one that lets go quickly, it is dying away.
// One shaper gives a gain, so both sides of a stereo sound can share it.
class TransientShaper
{
public:
    static constexpr float attackDecibels = 15.0f, sustainDecibels = 24.0f; // the most either can add or take away

    void prepare (double sampleRate) noexcept
    {
        const auto keep = [sampleRate] (double seconds) { return (float) std::exp (-1.0 / (seconds * sampleRate)); };
        quickRise = keep (0.0004);
        slowRise = keep (0.010);
        shortFall = keep (0.030);
        longFall = keep (0.400);
        peakFall = keep (0.012); // longer than a low drum's half cycle, so the followers see its size, not its wave
        glide = keep (0.0004);
        reset();
    }
    void reset() noexcept { peak = quick = slow = brief = lasting = 0.0f; gain = 1.0f; }

    // Loudness is the sound's size now (of both sides, the larger); attack and sustain are -1 to 1, 0 changes nothing.
    float gainFor (float loudness, float attack, float sustain) noexcept
    {
        peak = std::max (loudness, peak * peakFall);
        follow (quick, peak, quickRise, shortFall);
        follow (slow, peak, slowRise, shortFall);
        follow (brief, peak, quickRise, shortFall);
        follow (lasting, peak, quickRise, longFall);

        float wanted = 1.0f;
        if (attack != 0.0f || sustain != 0.0f)
        {
            constexpr float quiet = 1.0e-4f; // -80 dB: below it there is nothing to shape
            const float beginning = 1.0f - (slow + quiet) / (std::max (quick, slow) + quiet);       // 0 to 1
            const float ending = 1.0f - (brief + quiet) / (std::max (lasting, brief) + quiet);
            const float decibels = attack * attackDecibels * beginning + sustain * sustainDecibels * ending;
            wanted = std::exp (0.11512925f * decibels);
        }
        gain = wanted + glide * (gain - wanted);
        return gain;
    }

private:
    static void follow (float& level, float target, float rise, float fall) noexcept
    {
        level = target + (target > level ? rise : fall) * (level - target);
    }

    float quickRise = 0.0f, slowRise = 0.0f, shortFall = 0.0f, longFall = 0.0f, peakFall = 0.0f, glide = 0.0f;
    float peak = 0.0f, quick = 0.0f, slow = 0.0f, brief = 0.0f, lasting = 0.0f, gain = 1.0f;
};
} // namespace omega
