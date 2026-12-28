#pragma once

#include "Audio/Smoother.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

namespace omega
{
// A spring tank. A spring lets high notes through faster than low ones, so a knock comes back as a chirp, again and again:
// the "boing". Two springs, each a loop of a delay line, a chain of all-pass filters that makes the chirp, and a low-pass,
// with a slow random wobble. After Valimaki, Parker and Abel, "Parametric Spring Reverberation Effect", JAES 2010, and
// Parker, "Efficient Dispersion Generation Structures for Spring Reverb Emulation", EURASIP 2011. It is designed at 48 kHz;
// at higher rates each all-pass is stretched, so the chirp keeps its length. Mono in, stereo out, wet only.
// From mu-core's SpringReverb.h (mu 74f40827).
class SpringReverb
{
public:
    struct Settings
    {
        float decay = 2.0f;   // seconds to fall 60 dB, 0.3 to 6
        float tone = 0.5f;    // 0 dark to 1 bright
        float drip = 0.5f;    // 0 to 1: how much chirp
        float tension = 0.5f; // 0 long and slack to 1 short and tight
    };

    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate;
        stretch = std::max (1, (int) std::lround (sampleRate / 48000.0));
        for (auto& s : springs)
        {
            s.line.assign ((size_t) (sampleRate * slackest * ratios[1]) + 16, 0.0f);
            s.before.assign ((size_t) (stages * stretch), 0.0f);
            s.after.assign ((size_t) (stages * stretch), 0.0f);
            for (auto* g : { &s.delay, &s.gain, &s.chirp, &s.open })
                g->prepare (sampleRate, 0.02);
        }
        lowCut = share (120.0);
        highCut = share (5500.0);
        reset();
    }

    void reset() noexcept
    {
        std::uint32_t seed = 0x9e3779b9u;
        for (auto& s : springs)
        {
            std::fill (s.line.begin(), s.line.end(), 0.0f);
            std::fill (s.before.begin(), s.before.end(), 0.0f);
            std::fill (s.after.begin(), s.after.end(), 0.0f);
            s.write = s.place = s.untilWobble = 0;
            s.dark = s.wobble = s.wobbleTo = 0.0f;
            s.random = seed;
            seed += 0x7f4a7c15u;
        }
        low = band = 0.0f;
        snapNext = true;
    }

    void set (const Settings& given) noexcept
    {
        const float seconds = slackest + (tightest - slackest) * std::clamp (given.tension, 0.0f, 1.0f);
        const float turn = -(0.15f + 0.55f * std::clamp (given.drip, 0.0f, 1.0f)); // below 0: low notes come later
        const bool snap = std::exchange (snapNext, false);
        for (int i = 0; i < 2; ++i)
        {
            auto& s = springs[i];
            const float round = seconds * ratios[i] * (float) sampleRate;
            const float chainDelay = (float) (stages * stretch) * (1.0f - turn) / (1.0f + turn); // the filters' own, at low notes
            const float to[] = { std::max (8.0f, round - chainDelay),
                                 std::pow (10.0f, -3.0f * seconds * ratios[i] / std::clamp (given.decay, 0.3f, 6.0f)),
                                 turn, share (1500.0 + 4500.0 * std::clamp (given.tone, 0.0f, 1.0f)) };
            Smoother* glides[] = { &s.delay, &s.gain, &s.chirp, &s.open };
            for (int g = 0; g < 4; ++g)
            {
                glides[g]->setTarget (to[g]);
                if (snap)
                    glides[g]->snapTo (to[g]);
            }
        }
    }

    void tick (float in, float& left, float& right) noexcept
    {
        band += highCut * (in - band);
        low += lowCut * (band - low);
        const float a = springs[0].tick (band - low, stretch), b = springs[1].tick (band - low, stretch);
        left = 0.8f * a + 0.2f * b;
        right = 0.8f * b + 0.2f * a;
    }

private:
    static constexpr int stages = 64;
    static constexpr float tightest = 0.030f, slackest = 0.060f; // seconds there and back
    static constexpr float ratios[2] = { 1.0f, 1.29f };          // so the two never line up

    struct Spring
    {
        float tick (float in, int stretch) noexcept
        {
            // A new random place to wobble to now and then, reached slowly.
            if (--untilWobble <= 0)
            {
                random ^= random << 13;
                random ^= random >> 17;
                random ^= random << 5;
                wobbleTo = 1.5f * (float) stretch * ((float) (random & 0xffff) / 32768.0f - 1.0f);
                untilWobble = 2048 * stretch;
            }
            wobble += (0.0005f / (float) stretch) * (wobbleTo - wobble);

            const int size = (int) line.size();
            const float d = std::clamp (delay.next() + wobble, 4.0f, (float) (size - 4));
            const int whole = (int) d;
            const float part = d - (float) whole;
            const auto at = [&] (int age) { const int i = write - age; return line[(size_t) (i < 0 ? i + size : i)]; };
            float x = at (whole) + part * (at (whole + 1) - at (whole));

            const float turn = chirp.next();
            for (int s = 0; s < stages; ++s)
            {
                const auto k = (size_t) (s * stretch + place);
                const float y = turn * x + before[k] - turn * after[k];
                before[k] = x;
                after[k] = x = y;
            }
            if (++place >= stretch)
                place = 0;

            dark += open.next() * (x - dark);
            line[(size_t) write] = in + gain.next() * dark;
            if (++write >= size)
                write = 0;
            return dark;
        }

        std::vector<float> line = std::vector<float> (16, 0.0f), before = std::vector<float> (stages, 0.0f), after = before;
        int write = 0, place = 0, untilWobble = 0;
        float dark = 0.0f, wobble = 0.0f, wobbleTo = 0.0f;
        std::uint32_t random = 1;
        Smoother delay, gain, chirp, open;
    };

    // A one-pole filter's step for a corner in Hz.
    float share (double hz) const noexcept { return (float) (1.0 - std::exp (-6.283185307179586 * hz / sampleRate)); }

    double sampleRate = 48000.0;
    int stretch = 1;
    float lowCut = 0.0f, highCut = 0.0f, low = 0.0f, band = 0.0f;
    Spring springs[2];
    bool snapNext = true;
};
} // namespace omega
