#pragma once

#include "Audio/DcBlocker.h"
#include "Audio/Smoother.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace omega
{
// Echoes, a line for each side. The repeats can be darkened (tone), driven (dirt), spread by a little more time on the
// right, or sent from side to side (ping-pong). Gives only its wet sound. From mu-core's DelaySlot (mu 74f40827).
class StereoDelay
{
public:
    struct Settings
    {
        float timeMs = 375.0f;    // held to the longest time given to prepare
        float feedback = 0.45f;   // 0 to 0.98
        float spread = 0.0f;      // 0 to 1: up to a tenth more time on the right
        float dirt = 0.0f;        // 0 to 1
        float toneHz = 20000.0f;  // open from there
        bool pingPong = false;
    };

    void prepare (double newSampleRate, double longestSeconds)
    {
        sampleRate = newSampleRate;
        longest = (float) (longestSeconds * sampleRate);
        for (auto& b : buffer)
            b.assign ((size_t) (longest * 1.1f) + 8, 0.0f);
        for (auto* s : { &feedback, &dirt, &tone, &crossed })
            s->prepare (sampleRate, 0.02);
        glide = 1.0 - std::exp (-1.0 / (0.05 * sampleRate));
        reset();
    }

    // Quick however long the lines are: they are marked as not written yet, not cleared.
    void reset() noexcept
    {
        write = filled = 0;
        for (auto& d : dark)
            d = 0.0f;
        for (auto& b : dc)
            b.prepare (sampleRate);
        snapNext = true;
    }

    void set (const Settings& s) noexcept
    {
        // As a share of the way to the new value each sample; open for good from 15 to 20 kHz, so the knob's top has no step.
        const double closed = 1.0 - std::exp (-6.283185307179586 * std::min ((double) s.toneHz, 0.45 * sampleRate) / sampleRate);
        const double open = std::clamp (((double) s.toneHz - 15000.0) / 5000.0, 0.0, 1.0);
        const float t = (float) (closed + (1.0 - closed) * open);

        wanted[0] = std::clamp ((double) s.timeMs * 0.001 * sampleRate, 2.0, (double) longest);
        wanted[1] = wanted[0] * (1.0 + 0.1 * (double) std::clamp (s.spread, 0.0f, 1.0f));
        feedback.setTarget (std::clamp (s.feedback, 0.0f, 0.98f));
        dirt.setTarget (s.dirt);
        tone.setTarget (t);
        crossed.setTarget (s.pingPong ? 1.0f : 0.0f);
        if (std::exchange (snapNext, false))
        {
            delay[0] = wanted[0];
            delay[1] = wanted[1];
            feedback.snapTo (std::clamp (s.feedback, 0.0f, 0.98f));
            dirt.snapTo (s.dirt);
            tone.snapTo (t);
            crossed.snapTo (s.pingPong ? 1.0f : 0.0f);
        }
    }

    // How long it may be quiet and still have something to say, in samples.
    int longestGap() const noexcept { return (int) (2.0 * std::max (wanted[1], delay[1])) + 1; }

    void tick (float& left, float& right) noexcept
    {
        const float back = feedback.next(), drive = dirt.next(), open = tone.next(), cross = crossed.next();
        float heard[2], again[2];
        for (int c = 0; c < 2; ++c)
        {
            delay[c] += glide * (wanted[c] - delay[c]);
            heard[c] = read (buffer[c], delay[c]);
            dark[c] += open * (heard[c] * back - dark[c]);
            again[c] = dc[c].process (driven (dark[c], drive)); // an offset would build up round the loop
        }
        // Straight: each side feeds itself. Ping-pong: both go in on the left, and each side feeds the other.
        const float straightLeft = left + again[0], straightRight = right + again[1];
        const float crossLeft = 0.5f * (left + right) + again[1], crossRight = again[0];
        buffer[0][(size_t) write] = straightLeft + (crossLeft - straightLeft) * cross;
        buffer[1][(size_t) write] = straightRight + (crossRight - straightRight) * cross;
        const int size = (int) buffer[0].size();
        if (++write >= size)
            write = 0;
        filled = std::min (filled + 1, size);
        left = heard[0];
        right = heard[1];
    }

private:
    // Between samples by a four-point cubic (Hermite) curve; what was not written since the reset is silence.
    float read (const std::vector<float>& line, double samples) const noexcept
    {
        const int size = (int) line.size();
        const double d = std::clamp (samples, 2.0, (double) (size - 4));
        const int whole = (int) d;
        const float part = (float) (d - whole);
        if (whole - 1 > filled)
            return 0.0f;
        const auto at = [&] (int age) { const int i = write - age; return age <= filled ? line[(size_t) (i < 0 ? i + size : i)] : 0.0f; };
        const float newer = at (whole - 1), here = at (whole), older = at (whole + 1), oldest = at (whole + 2);
        const float c1 = 0.5f * (older - newer), c2 = newer - 2.5f * here + 2.0f * older - 0.5f * oldest,
                    c3 = 0.5f * (oldest - newer) + 1.5f * (here - older);
        return ((c3 * part + c2) * part + c1) * part + here;
    }

    static float driven (float x, float amount) noexcept
    {
        const float gain = 1.0f + amount * 8.0f;
        return x + (std::tanh (x * gain) / gain - x) * amount;
    }

    double sampleRate = 48000.0, glide = 1.0;
    std::vector<float> buffer[2] { std::vector<float> (8, 0.0f), std::vector<float> (8, 0.0f) };
    float longest = 4.0f, dark[2] {};
    double wanted[2] { 2.0, 2.0 }, delay[2] { 2.0, 2.0 };
    int write = 0, filled = 0;
    DcBlocker dc[2];
    Smoother feedback, dirt, tone, crossed;
    bool snapNext = true;
};
} // namespace omega
