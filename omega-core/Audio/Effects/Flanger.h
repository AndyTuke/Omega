#pragma once

#include "Audio/Effects/ModulatedDelayLine.h"
#include "Audio/Smoother.h"

#include <cmath>
#include <utility>

namespace omega
{
// A copy of the sound a few milliseconds late, by an amount that sways, fed back into itself: with the dry sound beside it,
// a comb of notches that sweeps. Gives only its wet sound. From mu-core's FlangerCore.h (mu 74f40827).
class Flanger
{
public:
    struct Settings
    {
        float rate = 0.5f;     // Hz
        float depth = 0.5f;    // 0 to 1
        float feedback = 0.0f; // -1 to 1; below 0 turns the fed-back sound over, for a hollower comb
    };

    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate;
        for (auto& l : line)
            l.prepare (sampleRate, 0.012);
        rate.prepare (sampleRate, 0.015);
        feedback.prepare (sampleRate, 0.015);
        depth.prepare (sampleRate, 0.05); // moves the read point, so slower
        shortest = std::max (2.0f, (float) (0.00005 * sampleRate)); // the same top notch at every sample rate
        reset();
    }

    void reset() noexcept
    {
        for (auto& l : line)
            l.clear();
        fedBack[0] = fedBack[1] = 0.0f;
        phase = 0.0;
        snapNext = true;
    }

    void set (const Settings& s) noexcept
    {
        const float f = 0.95f * std::clamp (s.feedback, -1.0f, 1.0f);
        rate.setTarget (s.rate);
        depth.setTarget (s.depth);
        feedback.setTarget (f);
        if (std::exchange (snapNext, false))
        {
            rate.snapTo (s.rate);
            depth.snapTo (s.depth);
            feedback.snapTo (f);
        }
    }

    void tick (float& left, float& right) noexcept
    {
        const float sway = (float) std::sin (phase * 6.283185307179586);
        const float delay = std::max (shortest, centreMs * 0.001f * (float) sampleRate * (1.0f + depth.next() * sway));
        const float back = feedback.next();
        float* sides[] = { &left, &right };
        for (int c = 0; c < 2; ++c)
        {
            const float wet = line[c].read (delay);
            line[c].push (*sides[c] + std::tanh (fedBack[c] * back)); // the bend keeps loud sound from running away
            *sides[c] = fedBack[c] = wet;
        }
        phase += (double) rate.next() / sampleRate;
        phase -= std::floor (phase);
    }

private:
    static constexpr float centreMs = 5.25f;

    double sampleRate = 48000.0, phase = 0.0;
    ModulatedDelayLine line[2];
    float fedBack[2] {}, shortest = 2.0f;
    Smoother rate, depth, feedback;
    bool snapNext = true;
};
} // namespace omega
