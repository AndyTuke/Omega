#pragma once

#include "Audio/VolcaDrumParams.h"

#include <Audio/Noise.h>
#include <Audio/Oscillator.h>
#include <Audio/StateVariableFilter.h>
#include <Audio/SwitchFade.h>
#include <Sequencer/Random.h>

namespace omega::volcadrum
{
// One layer: a wave or filtered noise, something that moves its pitch, and an envelope that rises and falls once. A hit while it
// still sounds goes on from where the envelope and the wave are, so it never clicks.
class Layer
{
public:
    using Knobs = LayerValues;

    explicit Layer (std::uint32_t seed) noexcept : noise (seed), dice (seed) {}

    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        tuneEvery = std::max (1, (int) std::lround (sampleRate / 24000.0));
        wave.prepare (sampleRate);
        filter.prepare (sampleRate);
        noise.prepare (sampleRate);
        change.prepare (sampleRate, 0.002);
        strengthGlide = 1.0f - (float) std::exp (-1.0 / (0.001 * sampleRate));
        stage = Stage::idle;
        level = 0.0f;
        untilTuned = 0;
    }

    void hit (float newStrength, int sound) noexcept
    {
        strength = newStrength;
        if (isIdle())
        {
            wave.reset();
            filter.reset();
            strengthNow = strength;
            source = sourceOf (sound);
            untilTuned = 0;
        }
        modulator = modulatorOf (sound);
        shape = shapeOf (sound);
        bend = 1.0f;
        turned = 0.0f;
        chosen = dice.nextBipolar();
        peaksLeft = shape == peaks ? 3 : 0;
        stage = Stage::rising;
    }
    void cut() noexcept // another part silences it
    {
        if (! isIdle())
            stage = Stage::cut;
    }
    bool isIdle() const noexcept { return stage == Stage::idle; }

    // One sample. semitone: its pitch above the lowest, before what moves it.
    float next (const Knobs& k, float semitone, int sound) noexcept
    {
        if (isIdle())
            return 0.0f;
        if (--untilTuned <= 0)
            tune (k, semitone);
        moveEnvelope();

        // Another source is taken up while the sound is held down for a moment.
        const float open = change.next (source == sourceOf (sound));
        if (open <= 0.0f)
        {
            source = sourceOf (sound);
            tune (k, semitone);
        }
        float s = 0.0f;
        if (source <= saw)
            s = wave.next (source == sine ? Waveform::sine : Waveform::saw) * (source == saw ? 0.7f : 1.0f);
        else
        {
            const auto f = filter.process (noise.next());
            s = noiseGain * (source == highNoise ? f.high : source == lowNoise ? f.low : f.band);
        }
        strengthNow += strengthGlide * (strength - strengthNow);
        return s * level * strengthNow * open;
    }

private:
    enum class Stage { idle, rising, falling, cut };

    // What the knobs come to, 24000 times a second: that is as fine as a pitch needs.
    void tune (const Knobs& k, float semitone) noexcept
    {
        untilTuned = tuneEvery;
        const float samples = (float) sampleRate, step = (float) tuneEvery / samples;
        float move = 0.0f;
        if (modulator == riseFall)
        {
            move = bend;
            bend *= std::exp (-step * 5.0f / fallSeconds (k[rate]));
        }
        else
        {
            turned += modulatorHertz (k[rate]) * step;
            if (turned >= 1.0f)
            {
                turned -= std::floor (turned);
                chosen = dice.nextBipolar();
            }
            move = modulator == oscillate ? std::sin (6.2831853f * turned) : chosen;
        }
        const float hertz = std::clamp (hertzOf (semitone + bendOf (k[amount]) * move), 1.0f, 18000.0f);
        if (source <= saw)
            wave.setFrequency (hertz);
        else
        {
            filter.setCutoff (hertz);
            filter.setResonance (source == bandNoise ? 0.86f : 0.45f);
            // The narrower the band that is left, the more of it: about as loud wherever the knob is.
            const float place = std::clamp (hertz / 18000.0f, 0.004f, 1.0f);
            noiseGain = source == highNoise ? 0.8f : std::min (source == bandNoise ? 7.0f : 5.0f, (source == bandNoise ? 1.6f : 0.9f) / std::sqrt (place));
        }

        const float rise = attackSeconds (k[attack]), fall = releaseSeconds (k[release]);
        riseLinear = 1.0f / (rise * samples);
        riseCurved = 1.0f - std::exp (-1.8f / (rise * samples)); // it is up after that time, aimed at 1.2
        fallLinear = 1.0f / (fall * samples);
        fallCurved = std::exp (-6.9f / (fall * samples));
        // Peaks: each is up in a millisecond and falls until the next; ATTACK is how far apart they are.
        const float gap = 0.006f + std::min (0.2f, 0.25f * rise);
        peakRise = 1.0f / (0.001f * samples);
        peakFall = std::exp (-2.2f / (gap * samples));
        peakSamples = (int) (gap * samples);
        cutStep = 1.0f / (0.003f * samples);
    }

    void moveEnvelope() noexcept
    {
        switch (stage)
        {
            case Stage::rising:
                level += shape == peaks ? peakRise : shape == linear ? riseLinear : riseCurved * (1.2f - level);
                if (level >= 1.0f)
                {
                    level = 1.0f;
                    stage = Stage::falling;
                    untilPeak = peaksLeft > 0 ? peakSamples : 0;
                }
                break;
            case Stage::falling:
                if (untilPeak > 0)
                {
                    level *= peakFall;
                    if (--untilPeak == 0)
                    {
                        --peaksLeft;
                        stage = Stage::rising;
                    }
                }
                else
                    level = shape == linear ? level - fallLinear : level * fallCurved;
                if (level < 1.0e-4f)
                    stop();
                break;
            case Stage::cut:
                if ((level -= cutStep) <= 0.0f)
                    stop();
                break;
            case Stage::idle: break;
        }
    }
    void stop() noexcept
    {
        level = 0.0f;
        stage = Stage::idle;
    }

    Oscillator wave;
    WhiteNoise noise;
    StateVariableFilter filter;
    SwitchFade change;
    Random dice;
    double sampleRate = 96000.0;
    Stage stage = Stage::idle;
    int source = sine, modulator = riseFall, shape = linear;
    int tuneEvery = 4, untilTuned = 0, peaksLeft = 0, untilPeak = 0, peakSamples = 1000;
    float level = 0.0f, strength = 1.0f, strengthNow = 1.0f, strengthGlide = 0.01f;
    float bend = 0.0f, turned = 0.0f, chosen = 0.0f, noiseGain = 1.0f;
    float riseLinear = 0.01f, riseCurved = 0.01f, fallLinear = 0.001f, fallCurved = 0.999f, peakRise = 0.01f, peakFall = 0.999f, cutStep = 0.01f;
};
} // namespace omega::volcadrum
