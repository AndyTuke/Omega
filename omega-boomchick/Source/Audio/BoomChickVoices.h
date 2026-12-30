#pragma once

#include "Audio/BoomChickParams.h"

#include <Audio/AntiderivativeShaper.h>
#include <Audio/Noise.h>
#include <Audio/Oscillator.h>
#include <Audio/StateVariableFilter.h>
#include <Audio/StruckCapacitor.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

// The five voices, each made only for its drum, as on the original. Each gives about -1 to 1. A hit over a sounding drum
// tops its envelope up from where it is and leaves its oscillator running, so that no retrigger clicks.
namespace omega::boomchick
{
inline constexpr float tau = 6.2831853f;

// A rounded envelope and whether anything is left of it. Time constants are a fifth of what a knob calls the decay.
class Fall
{
public:
    void prepare (double sampleRate, double attack) noexcept { cap.prepare (sampleRate, attack); value = 0.0f; seconds = -1.0f; }
    void setDecay (float timeConstant) noexcept
    {
        if (timeConstant != seconds)
            cap.setTimeConstant (seconds = timeConstant);
    }
    void hit() noexcept { cap.hit (1.0f); struck = true; }
    float next() noexcept { struck = false; return value = cap.next(); }
    float now() const noexcept { return value; }
    bool isSilent() const noexcept { return value == 0.0f && ! struck; }

private:
    StruckCapacitor cap;
    float value = 0.0f, seconds = -1.0f;
    bool struck = false;
};

// A sine that falls a little in pitch as it starts, into an overdrive that runs from clean to a square. The drive comes after
// the envelope, so a driven kick cleans up as it dies away.
class KickVoice
{
public:
    KickVoice() { shaper.build ([] (double u) { return std::tanh (u); }, 40.0); }
    void prepare (double sampleRate) noexcept
    {
        rate = (float) sampleRate;
        level.prepare (sampleRate, 0.0012); // slowly enough not to click on a sounding drum
        bend.prepare (sampleRate, 0.001);
        bend.setDecay (0.012f);
        shaper.reset();
        phase = 0.0f;
    }
    void strike() noexcept
    {
        if (level.isSilent())
            phase = 0.0f;
        level.hit();
        bend.hit();
    }
    float next (float pitch, float drive, float decay) noexcept
    {
        if (level.isSilent())
            return 0.0f;
        level.setDecay (decay);
        const float hz = pitch * (1.0f + 2.5f * bend.next());
        phase += hz / rate;
        phase -= std::floor (phase);
        const float gain = 0.4f * std::exp (4.4f * drive); // to 32 times
        return shaper.process (gain * level.next() * std::sin (tau * phase)) / std::tanh (gain);
    }

private:
    AntiderivativeShaper<> shaper;
    Fall level, bend;
    float rate = 96000.0f, phase = 0.0f;
};

// Two modes of a drum skin and a rattle of noise with a fall of its own, through a tilt: TONE to the left lifts the low end
// at the high end's cost, and to the right the other way.
class SnareVoice
{
public:
    void prepare (double sampleRate) noexcept
    {
        rate = (float) sampleRate;
        body.prepare (sampleRate, 0.0003);
        body.setDecay (0.055f);
        rattle.prepare (sampleRate, 0.0003);
        bend.prepare (sampleRate, 0.0002);
        bend.setDecay (0.01f);
        noise.prepare (sampleRate);
        band.prepare (sampleRate);
        band.setCutoff (1400.0);
        band.setResonance (0.15f);
        split = 1.0f - std::exp (-tau * 700.0f / rate);
        low = 0.0f;
        phases = {};
    }
    void strike() noexcept
    {
        if (body.isSilent())
            phases = {};
        body.hit();
        rattle.hit();
        bend.hit();
    }
    float next (float tone, float noiseLevel, float noiseDecay) noexcept
    {
        if (body.isSilent() && rattle.isSilent() && std::fabs (low) < 1.0e-6f)
            return 0.0f;
        rattle.setDecay (noiseDecay);
        const float up = 1.0f + 0.5f * bend.next(), skin = body.next();
        float struck = 0.0f;
        for (size_t i = 0; i < phases.size(); ++i)
        {
            phases[i] += modes[i] * up / rate;
            phases[i] -= std::floor (phases[i]);
            struck += (i == 0 ? 0.6f : 0.3f) * std::sin (tau * phases[i]);
        }
        const float dry = skin * struck + 1.1f * noiseLevel * rattle.next() * band.process (noise.next()).high;
        low += split * (dry - low);
        const float lift = std::exp2 (2.0f * tone); // 12 dB each way
        return (low / lift + (dry - low) * lift) / (1.0f + 0.35f * std::fabs (tone));
    }

private:
    static constexpr std::array<float, 2> modes { 185.0f, 331.0f };
    Fall body, rattle, bend;
    WhiteNoise noise { 0x51u };
    StateVariableFilter band;
    std::array<float, 2> phases {};
    float rate = 96000.0f, split = 0.05f, low = 0.0f;
};

// The two drums, after the drum synthesizers of the seventies: a sine that can be squared, a sweep onto its pitch from above
// or below, and an oscillator that bends the pitch, from a slow wobble to a clang.
class DrumVoice
{
public:
    explicit DrumVoice (std::uint32_t seed) : noise (seed) { shaper.build ([] (double u) { return std::tanh (u); }, 30.0); }
    void prepare (double sampleRate) noexcept
    {
        rate = (float) sampleRate;
        level.prepare (sampleRate, 0.0004);
        sweep.prepare (sampleRate, 0.0003);
        shaper.reset();
        modulator.prepare (sampleRate);
        glide = 1.0f - std::exp (-1.0f / (0.003f * rate));
        phase = held = untilNoise = 0.0f;
        amounts = {};
    }
    void strike() noexcept
    {
        if (level.isSilent())
        {
            phase = 0.0f;
            modulator.reset();
        }
        level.hit();
        sweep.hit();
    }
    // knobs: seven, in the order of drum1FmPitch and on.
    float next (const float* knobs, int wave) noexcept
    {
        constexpr int fmPitch = 0, fmDepth = 1, decay = 2, pitch = 3, sweepAmount = 4, shape = 5;
        if (level.isSilent())
            return 0.0f;
        level.setDecay (0.5f * knobs[decay]);
        sweep.setDecay (0.25f * knobs[decay]);

        // The four sources fade into one another when the wave is changed.
        const bool noisy = wave >= fmNoise;
        const int base = wave > fmNoise ? wave - fmTriangleNoise : wave;
        const float share = wave > fmNoise ? 0.6f : 1.0f;
        for (int i = 0; i < 4; ++i)
            amounts[(size_t) i] += glide * ((i == fmNoise ? (noisy ? share : 0.0f) : i == base ? share : 0.0f) - amounts[(size_t) i]);
        if ((untilNoise -= 12.0f * knobs[fmPitch] / rate) <= 0.0f) // FM PITCH is how fast the noise is, too
        {
            untilNoise += 1.0f;
            untilNoise = std::max (untilNoise, 0.0f);
            held = noise.next();
        }
        modulator.setFrequency (knobs[fmPitch]);
        float bend = amounts[fmNoise] * held;
        bend += amounts[fmTriangle] * modulator.peek (Waveform::triangle) + amounts[fmSaw] * modulator.peek (Waveform::saw);
        bend += amounts[fmSquare] * modulator.next (Waveform::pulse);

        const float octaves = 3.0f * knobs[fmDepth] * knobs[fmDepth] * bend + 3.5f * knobs[sweepAmount] * -sweep.next();
        phase += std::min (knobs[pitch] * std::exp2 (octaves), 0.2f * rate) / rate;
        phase -= std::floor (phase);
        const float gain = 0.5f * std::exp (3.7f * knobs[shape]); // to 20 times: a square with soft corners
        const float loud = (1.0f - 0.35f * knobs[shape]) / std::tanh (gain); // a square is louder than a sine as high
        return level.next() * loud * shaper.process (gain * std::sin (tau * phase));
    }

private:
    AntiderivativeShaper<> shaper;
    Fall level, sweep;
    Oscillator modulator;
    WhiteNoise noise;
    std::array<float, 4> amounts {};
    float rate = 96000.0f, glide = 0.01f, phase = 0.0f, held = 0.0f, untilNoise = 0.0f;
};

// Six square waves that do not fit together, through a filter that takes the low end away. The open hat stays up for its
// length and then falls as the closed one does; a closed one cuts it short.
class HatsVoice
{
public:
    void prepare (double sampleRate) noexcept
    {
        rate = (float) sampleRate;
        level.prepare (sampleRate, 0.0002);
        filter.prepare (sampleRate);
        filter.setResonance (0.3f);
        tidy.prepare (sampleRate);
        for (size_t i = 0; i < metal.size(); ++i)
            metal[i].prepare (sampleRate);
        noise.prepare (sampleRate);
        open = 0;
    }
    void strike (bool isOpen, float openSeconds) noexcept
    {
        level.hit();
        open = isOpen ? (int) (openSeconds * rate) : 0;
    }
    float next (float pitch, float cutoff, float decay) noexcept
    {
        if (level.isSilent())
            return 0.0f;
        if (open > 0)
        {
            --open;
            level.hit();
        }
        level.setDecay (decay);
        const float higher = std::exp2 (3.0f * (pitch - 0.5f));
        float sum = 0.0f;
        for (size_t i = 0; i < metal.size(); ++i)
        {
            metal[i].setFrequency (partials[i] * higher);
            sum += metal[i].next (Waveform::pulse);
        }
        filter.setCutoff (cutoff);
        tidy.setCutoff (0.7f * cutoff);
        // The higher the filter, the less is left: some of it is made up for.
        const float loud = 1.3f * std::sqrt (std::max (1.0f, cutoff / 3000.0f));
        return level.next() * loud * tidy.process (filter.process (sum / 3.0f + 0.12f * noise.next()).high).high;
    }

private:
    static constexpr std::array<float, 6> partials { 317.0f, 466.0f, 571.0f, 813.0f, 839.0f, 1243.0f };
    Fall level;
    StateVariableFilter filter, tidy;
    std::array<Oscillator, 6> metal;
    WhiteNoise noise { 0x77u };
    float rate = 96000.0f;
    int open = 0;
};
} // namespace omega::boomchick
