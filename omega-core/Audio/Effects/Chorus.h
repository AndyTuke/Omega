#pragma once

#include "Audio/Effects/ModulatedDelayLine.h"
#include "Audio/Smoother.h"

#include <cmath>
#include <utility>

namespace omega
{
// Up to four copies of the sound, each a little late by an amount that sways, added together. Gives only its wet sound.
// The copies sway a quarter of a turn apart at slightly different speeds, so they never lock together; `spread` widens the
// right side's sway on every other copy, which is what makes it stereo. From mu-core's ChorusCore.h (mu 74f40827).
class Chorus
{
public:
    struct Settings
    {
        float rate = 1.0f;   // Hz
        float depth = 0.5f;  // 0 to 1
        int voices = 2;      // 2 to 4
        float spread = 0.5f; // 0 to 1
    };

    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate;
        for (auto& l : line)
            l.prepare (sampleRate, 0.07);
        rate.prepare (sampleRate, 0.015);
        spread.prepare (sampleRate, 0.05);
        depth.prepare (sampleRate, 0.05); // moves the read point, so slower: a fast jump would play the line backwards
        for (auto& g : voiceGain)
            g.prepare (sampleRate, 0.02);
        reset();
    }

    void reset() noexcept
    {
        for (auto& l : line)
            l.clear();
        for (int v = 0; v < maxVoices; ++v)
            phase[v] = (double) v / maxVoices;
        snapNext = true;
    }

    // The first settings after a reset are taken at once; later ones glide.
    void set (const Settings& s) noexcept
    {
        voices = std::clamp (s.voices, 2, maxVoices);
        rate.setTarget (s.rate);
        depth.setTarget (s.depth);
        spread.setTarget (s.spread);
        for (int v = 0; v < maxVoices; ++v)
            voiceGain[v].setTarget (v < voices ? 1.0f : 0.0f);
        if (std::exchange (snapNext, false))
        {
            rate.snapTo (s.rate);
            depth.snapTo (s.depth);
            spread.snapTo (s.spread);
            for (int v = 0; v < maxVoices; ++v)
                voiceGain[v].snapTo (v < voices ? 1.0f : 0.0f);
        }
    }

    void tick (float& left, float& right) noexcept
    {
        const float centre = centreMs * 0.001f * (float) sampleRate;
        const float swing = swingMs * 0.001f * (float) sampleRate * depth.next();
        const double speed = (double) rate.next() / sampleRate;
        const float wide = 1.0f + 0.5f * spread.next();

        // Every copy sways on whether heard or not, so one that comes back is in step.
        float sumLeft = 0.0f, sumRight = 0.0f, gains = 0.0f;
        for (int v = 0; v < maxVoices; ++v)
        {
            const float gain = voiceGain[v].next();
            if (gain > 1.0e-4f)
            {
                const float sway = (float) std::sin (phase[v] * 6.283185307179586) * swing;
                sumLeft += gain * line[0].read (centre + sway);
                sumRight += gain * line[1].read (centre + sway * (v % 2 == 0 ? 1.0f : wide));
                gains += gain;
            }
            const double detune = 1.0 + ((double) v / (voices - 1) - 0.5) * 0.03;
            phase[v] += speed * detune;
            phase[v] -= std::floor (phase[v]);
        }
        line[0].push (left);
        line[1].push (right);
        left = gains > 0.0f ? sumLeft / gains : 0.0f;
        right = gains > 0.0f ? sumRight / gains : 0.0f;
    }

private:
    static constexpr int maxVoices = 4;
    static constexpr float centreMs = 30.0f, swingMs = 20.0f;

    double sampleRate = 48000.0;
    ModulatedDelayLine line[2];
    double phase[maxVoices] {};
    int voices = 2;
    Smoother rate, depth, spread, voiceGain[maxVoices];
    bool snapNext = true;
};
} // namespace omega
