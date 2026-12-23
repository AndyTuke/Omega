#pragma once

#include "Modulation/RackCables.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <atomic>
#include <cmath>

namespace omega::rack
{
// The rack's basic mixer: one mono channel per OUT jack, with level, pan, mute and solo, into a
// stereo master with its own level. Constant-power pan, scaled so a centred channel comes out at its
// own level on both sides (as an instrument's own plugin plays it). Gains glide over a few
// milliseconds so moving a control never clicks. No JUCE parameters here: the processor reads them
// and hands the values over once per block.
class RackMixer
{
public:
    struct ChannelSettings
    {
        float levelDb = 0.0f; // at or below kSilentDb the channel is off
        float pan = 0.0f;     // -1 left to +1 right
        bool mute = false, solo = false;
    };

    static constexpr float kSilentDb = -60.0f;

    void prepare (double sampleRate)
    {
        for (auto& g : gains)
            for (auto& side : g)
                side.reset (sampleRate, 0.02);
        master.reset (sampleRate, 0.02);
    }

    // Jump straight to the settings last given, without a glide: after prepare, so playback always
    // starts at the mixer's levels, never fading in from silence or from where it last stopped.
    void skipGlides() noexcept
    {
        for (auto& g : gains)
            for (auto& side : g)
                side.setCurrentAndTargetValue (side.getTargetValue());
        master.setCurrentAndTargetValue (master.getTargetValue());
    }

    void setSettings (const std::array<ChannelSettings, numSlots>& channels, float masterDb) noexcept
    {
        bool anySolo = false;
        for (const auto& c : channels)
            anySolo = anySolo || c.solo;

        for (size_t i = 0; i < channels.size(); ++i)
        {
            const auto& c = channels[i];
            const bool audible = ! c.mute && (! anySolo || c.solo);
            const float gain = audible ? toGain (c.levelDb) : 0.0f;
            const float angle = (juce::jlimit (-1.0f, 1.0f, c.pan) + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
            gains[i][0].setTargetValue (gain * juce::MathConstants<float>::sqrt2 * std::cos (angle));
            gains[i][1].setTargetValue (gain * juce::MathConstants<float>::sqrt2 * std::sin (angle));
        }
        master.setTargetValue (toGain (masterDb));
    }

    // Mix every channel (mono, numSamples each) into left and right, which are overwritten.
    void process (const std::array<const float*, numSlots>& channels, float* left, float* right, int numSamples) noexcept
    {
        for (int n = 0; n < numSamples; ++n)
        {
            float l = 0.0f, r = 0.0f;
            for (size_t i = 0; i < channels.size(); ++i)
            {
                const float x = channels[i][n];
                l += x * gains[i][0].getNextValue();
                r += x * gains[i][1].getNextValue();
            }
            const float m = master.getNextValue();
            left[n] = l * m;
            right[n] = r * m;
        }
    }

private:
    static float toGain (float db) noexcept { return db <= kSilentDb ? 0.0f : juce::Decibels::decibelsToGain (db); }

    std::array<std::array<juce::SmoothedValue<float>, 2>, numSlots> gains;
    juce::SmoothedValue<float> master;
};
} // namespace omega::rack
