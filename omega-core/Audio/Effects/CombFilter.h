#pragma once

#include "Audio/Effects/InsertEffect.h"

#include <numbers>
#include <vector>

namespace omega
{
// A short echo fed back so that whatever goes in rings at one pitch. Knobs: pitch Hz, feedback -95 to 95 % (below 0 an octave
// down and hollow), damp %, mix %. From mu-core's CombInsert (mu 74f40827).
class CombFilter : public InsertEffect
{
    static constexpr double lowest = 20.0;

    void allocate() override
    {
        for (auto* s : { &feedback, &mix })
            s->prepare (sampleRate, 0.005);
        delay.prepare (sampleRate, 0.002);
        size = (int) std::ceil (sampleRate / lowest) + 8;
        for (auto& l : line)
            l.assign ((size_t) size, 0.0f);
    }
    void clear() noexcept override
    {
        for (auto& l : line)
            std::fill (l.begin(), l.end(), 0.0f);
        damped[0] = damped[1] = 0.0f;
        write = 0;
    }
    void tune (const Knobs& k, bool atOnce) noexcept override
    {
        give (feedback, 0.01f * std::clamp (k[1], -95.0f, 95.0f), atOnce);
        give (mix, 0.01f * k[3], atOnce);
        // Damping: a low-pass in the loop from 20 kHz down to 800 Hz, out of the way at 0. What it delays at the pitch comes
        // off the echo, so it rings in tune.
        const double hz = std::max (lowest, (double) k[0]), d = 0.01 * k[2];
        pole = (float) (std::exp (-2.0 * std::numbers::pi * std::min (20000.0 * std::pow (0.04, d), 0.45 * sampleRate) / sampleRate) * std::min (1.0, d * 10.0));
        const double w = 2.0 * std::numbers::pi * hz / sampleRate;
        const double lag = std::atan2 (pole * std::sin (w), 1.0 - pole * std::cos (w)) / w;
        give (delay, (float) std::clamp (sampleRate / hz - lag, 2.0, (double) (size - 6)), atOnce);
    }
    void run (float* left, float* right, int n) noexcept override
    {
        for (int i = 0; i < n; ++i)
        {
            const float g = feedback.next(), m = mix.next(), back = delay.next();
            const int whole = (int) back;
            const float f = back - (float) whole;
            // A cubic through the four samples round the place.
            const float weight[] = { -f * (f - 1.0f) * (f - 2.0f) / 6.0f, (f + 1.0f) * (f - 1.0f) * (f - 2.0f) * 0.5f,
                                     -(f + 1.0f) * f * (f - 2.0f) * 0.5f, (f + 1.0f) * f * (f - 1.0f) / 6.0f };
            const float level = std::sqrt (1.0f - g * g); // as loud as what went in
            for (int s = 0; s < 2; ++s)
            {
                float& x = (s == 0 ? left : right)[i];
                float echo = 0.0f;
                for (int w = 0; w < 4; ++w)
                {
                    int at = write - whole + 1 - w;
                    if (at < 0)
                        at += size;
                    echo += weight[w] * line[s][(size_t) at];
                }
                damped[s] = echo + pole * (damped[s] - echo);
                const float y = std::clamp (x + g * damped[s], -1.0e4f, 1.0e4f);
                line[s][(size_t) write] = y;
                x += m * (y * level - x);
            }
            write = write + 1 == size ? 0 : write + 1;
        }
    }
    std::vector<float> line[2];
    Smoother feedback, mix, delay;
    float damped[2] {}, pole = 0.0f;
    int size = 8, write = 0;
};
} // namespace omega
