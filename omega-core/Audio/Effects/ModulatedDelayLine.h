#pragma once

#include <algorithm>
#include <vector>

namespace omega
{
// A mono delay line whose length may move: read between samples with a four-point cubic (Hermite) curve. For chorus and
// flanger. From mu-core's ModDelayLine.h (mu 74f40827).
class ModulatedDelayLine
{
public:
    void prepare (double sampleRate, double maxSeconds)
    {
        buffer.assign ((size_t) (sampleRate * maxSeconds) + 8, 0.0f);
        write = 0;
    }

    void clear() noexcept
    {
        std::fill (buffer.begin(), buffer.end(), 0.0f);
        write = 0;
    }

    // Once per sample, after that sample's reads.
    void push (float x) noexcept
    {
        buffer[(size_t) write] = x;
        if (++write >= size())
            write = 0;
    }

    // The sound `delay` samples ago, held between 2 (the curve needs a newer sample) and the line's length.
    float read (float delay) const noexcept
    {
        if (! (delay >= 2.0f)) // also catches a number that is none
            delay = 2.0f;
        const float d = std::min (delay, (float) (size() - 4));
        const int whole = (int) d;
        const float part = d - (float) whole;
        const float newer = at (whole - 1), here = at (whole), older = at (whole + 1), oldest = at (whole + 2);
        const float c1 = 0.5f * (older - newer), c2 = newer - 2.5f * here + 2.0f * older - 0.5f * oldest,
                    c3 = 0.5f * (oldest - newer) + 1.5f * (here - older);
        return ((c3 * part + c2) * part + c1) * part + here;
    }

private:
    int size() const noexcept { return (int) buffer.size(); }
    float at (int age) const noexcept
    {
        const int i = write - age;
        return buffer[(size_t) (i < 0 ? i + size() : i)];
    }

    std::vector<float> buffer = std::vector<float> (8, 0.0f);
    int write = 0;
};
} // namespace omega
