#pragma once

#include <Audio/Clap.h>
#include <Audio/Coil.h>
#include <Audio/Noise.h>
#include <Audio/StruckCapacitor.h>
#include <Audio/StruckRing.h>

#include <array>
#include <cmath>

namespace omega::rd78
{
// Sine waves that never stop, for the voices whose circuits have oscillators.
class Hum
{
public:
    void prepare (double sampleRate, double hz) noexcept
    {
        step = hz / sampleRate;
        at = 0.0;
    }
    float next() noexcept
    {
        if ((at += step) >= 1.0)
            at -= 1.0;
        return std::sin ((float) (6.283185307179586 * at));
    }

private:
    double at = 0.0, step = 0.01;
};

// One transistor both lets a sound through and bends it, so mixed notes make others between them. The coil after it takes
// the thump out.
inline float gated (float in, float level) noexcept { return level * (in + 0.5f * in * in); }

// Two notes a tritone or so apart, gated.
class Cowbell
{
public:
    void prepare (double sampleRate) noexcept
    {
        high.prepare (sampleRate, 800.0);
        low.prepare (sampleRate, 555.0);
        level.prepare (sampleRate, 0.0008);
        level.setTimeConstant (0.026);
        coil.tune (sampleRate, 1094.0, 2.0f);
    }
    void hit (float strength) noexcept { level.hit (strength); }
    float next() noexcept { return coil.next (gated (0.5f * (high.next() + low.next()), level.next())); }

private:
    Hum high, low;
    StruckCapacitor level;
    Coil coil;
};

// Three square waves that have nothing to do with each other. Above their third harmonic the coil lets nothing by, so it is
// left out, and nothing folds down.
class MetallicBeat
{
public:
    void prepare (double sampleRate) noexcept
    {
        constexpr double hz[] = { 6170.0, 5620.0, 4080.0 };
        for (std::size_t i = 0; i < waves.size(); ++i)
            waves[i].prepare (sampleRate, hz[i]);
        level.prepare (sampleRate, 0.0005);
        level.setTimeConstant (0.022);
        coil.tune (sampleRate, 5590.0, 3.0f);
    }
    void hit (float strength) noexcept { level.hit (strength); }
    float next() noexcept
    {
        float sum = 0.0f;
        for (auto& w : waves)
        {
            const float s = w.next();
            sum += s + (s - 4.0f / 3.0f * s * s * s); // a sine and a third of the one three times as high
        }
        return coil.next (gated (sum / 3.0f, level.next()));
    }

private:
    std::array<Hum, 3> waves;
    StruckCapacitor level;
    Coil coil;
};
} // namespace omega::rd78
