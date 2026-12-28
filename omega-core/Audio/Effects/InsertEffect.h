#pragma once

#include "Audio/Smoother.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace omega
{
// An effect with four knobs that goes into a channel and changes its whole sound in place (EQ, compressor, drive, ...). The
// base glides the knobs and tells the effect where they are every eight samples, so no knob steps and nothing depends on the
// block size. A knob that is a level should glide once more on its way to the sound (a Smoother per sample).
class InsertEffect
{
public:
    static constexpr int numKnobs = 4;
    using Knobs = std::array<float, numKnobs>; // in real units

    virtual ~InsertEffect() = default;

    void prepare (double rate)
    {
        sampleRate = rate;
        for (auto& k : glides)
            k.prepare (rate / tuneEvery, 0.01);
        allocate();
        reset();
    }

    // Empty and silent inside; the next knobs given are taken at once.
    void reset() noexcept
    {
        clear();
        snapNext = true;
        untilTune = 0;
    }

    void set (const Knobs& wanted) noexcept
    {
        for (size_t k = 0; k < wanted.size(); ++k)
            snapNext ? glides[k].snapTo (wanted[k]) : glides[k].setTarget (wanted[k]);
        fresh = fresh || snapNext;
        snapNext = false;
    }

    void process (float* left, float* right, int numSamples) noexcept
    {
        while (numSamples > 0)
        {
            if (untilTune == 0)
            {
                Knobs now;
                for (size_t k = 0; k < now.size(); ++k)
                    now[k] = glides[k].next();
                tune (now, std::exchange (fresh, false));
                untilTune = tuneEvery;
            }
            const int n = std::min (numSamples, untilTune);
            run (left, right, n);
            left += n;
            right += n;
            numSamples -= n;
            untilTune -= n;
        }
    }

protected:
    static constexpr int tuneEvery = 8;

    virtual void allocate() {}
    virtual void clear() noexcept = 0;
    virtual void tune (const Knobs&, bool atOnce) noexcept = 0; // atOnce: the first since reset, so nothing glides
    virtual void run (float* left, float* right, int numSamples) noexcept = 0;

    static void give (Smoother& s, float value, bool atOnce) noexcept { atOnce ? s.snapTo (value) : s.setTarget (value); }
    static float gainOf (float dB) noexcept { return std::pow (10.0f, dB * 0.05f); }

    double sampleRate = 48000.0;

private:
    std::array<Smoother, numKnobs> glides;
    int untilTune = 0;
    bool snapNext = true, fresh = false;
};
} // namespace omega
