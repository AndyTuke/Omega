#pragma once

#include "Audio/Smoother.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace omega
{
// A chain of filters that turn the phase and leave the level alone, their corner swept by a slow wave: with the dry sound
// beside it, a few notches that move. Gives only its wet sound. First-order all-pass sections, after Smith, "Physical Audio
// Signal Processing". From mu-core's PhaserCore.h (mu 74f40827).
class Phaser
{
public:
    static constexpr int maxStages = 12;

    struct Settings
    {
        float rate = 0.5f;     // Hz
        float depth = 0.5f;    // 0 to 1
        int stages = 6;        // even, 2 to 12
        float feedback = 0.0f; // 0 to 1
    };

    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate;
        rate.prepare (sampleRate, 0.015);
        depth.prepare (sampleRate, 0.015);
        feedback.prepare (sampleRate, 0.015);
        for (auto& p : pairs)
            p.prepare (sampleRate, 0.01);
        reset();
    }

    void reset() noexcept
    {
        for (auto& side : state)
            side.fill (0.0f);
        fedBack[0] = fedBack[1] = 0.0f;
        phase = 0.0;
        untilNext = 0;
        fresh = snapNext = true;
    }

    void set (const Settings& s) noexcept
    {
        const float f = 0.99f * std::clamp (s.feedback, 0.0f, 1.0f);
        const int wanted = std::clamp ((s.stages + 1) / 2, 1, maxStages / 2);
        rate.setTarget (s.rate);
        depth.setTarget (s.depth);
        feedback.setTarget (f);
        for (int p = 0; p < maxStages / 2; ++p)
            pairs[(size_t) p].setTarget (p < wanted ? 1.0f : 0.0f);
        if (std::exchange (snapNext, false))
        {
            rate.snapTo (s.rate);
            depth.snapTo (s.depth);
            feedback.snapTo (f);
            for (int p = 0; p < maxStages / 2; ++p)
                pairs[(size_t) p].snapTo (p < wanted ? 1.0f : 0.0f);
        }
    }

    void tick (float& left, float& right) noexcept
    {
        const double speed = (double) rate.next() / sampleRate;
        const float deep = depth.next(), back = feedback.next();
        // The corner is worked out every few samples and moved in a straight line between.
        if (--untilNext < 0)
        {
            if (std::exchange (fresh, false))
                turn = turnAt (phase, deep);
            turnStep = (turnAt (phase + speed * step, deep) - turn) / (float) step;
            untilNext = step - 1;
        }
        turn += turnStep;
        phase += speed;
        phase -= std::floor (phase);

        std::array<float, maxStages / 2> in {}; // how much of each pair is heard: a pair joins and leaves by a fade
        for (size_t p = 0; p < in.size(); ++p)
            in[p] = pairs[p].next();
        float* sides[] = { &left, &right };
        for (size_t c = 0; c < 2; ++c)
        {
            float x = *sides[c] + std::tanh (fedBack[c] * back);
            for (size_t p = 0; p < in.size(); ++p)
            {
                const float before = x;
                for (size_t s = p * 2; s < p * 2 + 2; ++s)
                {
                    const float y = turn * x + state[c][s];
                    state[c][s] = x - turn * y;
                    x = y;
                }
                x = before + (x - before) * in[p];
            }
            *sides[c] = fedBack[c] = x;
        }
    }

private:
    // The filters' coefficient at a place in the sweep: the corner goes from 200 Hz to 4 kHz at full depth.
    float turnAt (double place, float deep) const noexcept
    {
        const float sweep = 0.5f + 0.5f * (float) std::sin (6.283185307179586 * place) * deep;
        const float hz = std::clamp (200.0f * std::exp (sweep * 2.9957323f), 20.0f, 0.45f * (float) sampleRate);
        const float t = std::tan (3.14159265f * hz / (float) sampleRate);
        return (t - 1.0f) / (t + 1.0f);
    }

    static constexpr int step = 16;
    double sampleRate = 48000.0, phase = 0.0;
    std::array<float, maxStages> state[2] {};
    std::array<Smoother, maxStages / 2> pairs;
    float fedBack[2] {}, turn = 0.0f, turnStep = 0.0f;
    int untilNext = 0;
    Smoother rate, depth, feedback;
    bool fresh = true, snapNext = true;
};
} // namespace omega
