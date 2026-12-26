#pragma once

#include "Modulation/RackCables.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <atomic>
#include <cmath>

namespace omega::rack
{
// The rack's basic mixer: one channel per OUT jack, mono or stereo, with level, pan, mute and solo, into a
// stereo master with its own level. Each channel goes to the master or, with OWN OUT on, to its own
// output instead, never both (docs/rack/design.md, "Outputs"); on its own output the level, pan,
// mute and solo still apply, the master does not. Moving between the two crossfades, so never clicks. Constant-power pan, scaled so a centred channel comes out at its
// own level on both sides (as an instrument's own plugin plays it); on a stereo
// channel PAN is a balance, turning one side down. Gains glide over a few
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
        for (auto& r : toMain)
            r.reset (sampleRate, 0.02);
        for (auto& l : levels)
            l.reset (sampleRate, 0.02);
        master.reset (sampleRate, 0.02);
        routesGiven = false;
    }

    // Jump straight to the settings last given, without a glide: after prepare, so playback always
    // starts at the mixer's levels, never fading in from silence or from where it last stopped.
    void skipGlides() noexcept
    {
        for (auto& g : gains)
            for (auto& side : g)
                side.setCurrentAndTargetValue (side.getTargetValue());
        for (auto& l : levels)
            l.setCurrentAndTargetValue (l.getTargetValue());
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
            levels[i].setTargetValue (gain);
        }
        master.setTargetValue (toGain (masterDb));
    }

    // Which channels play on their own output (OWN OUT on and that output on in the host) rather than
    // in the master. The first call after prepare jumps there, so playback starts where it should.
    void setRoutes (const std::array<bool, numSlots>& ownOut) noexcept
    {
        for (size_t i = 0; i < ownOut.size(); ++i)
        {
            toMain[i].setTargetValue (ownOut[i] ? 0.0f : 1.0f);
            if (! routesGiven)
                toMain[i].setCurrentAndTargetValue (toMain[i].getTargetValue());
        }
        routesGiven = true;
    }

    // A channel's own output: its left and right (right null for a mono output; both null when the
    // host has it off).
    struct OwnOutput { float* left = nullptr; float* right = nullptr; };

    // A channel's two sides: the same pointer twice for a mono one.
    struct ChannelInput { const float* left = nullptr; const float* right = nullptr; };

    // Mix every channel (numSamples each) into left and right (null if the host has no main
    // out) and onto the own outputs; every one given is overwritten. A mono own output takes the
    // channel at its level, without the pan, both sides together.
    void process (const std::array<ChannelInput, numSlots>& channels, float* left, float* right,
                  const std::array<OwnOutput, numSlots>& own, int numSamples) noexcept
    {
        for (int n = 0; n < numSamples; ++n)
        {
            float l = 0.0f, r = 0.0f;
            for (size_t i = 0; i < channels.size(); ++i)
            {
                const float xl = channels[i].left[n], xr = channels[i].right[n];
                const float gl = gains[i][0].getNextValue(), gr = gains[i][1].getNextValue(), level = levels[i].getNextValue();
                const float inMain = toMain[i].getNextValue(), alone = 1.0f - inMain;
                l += xl * gl * inMain;
                r += xr * gr * inMain;
                if (own[i].left != nullptr)
                {
                    if (own[i].right != nullptr)
                    {
                        own[i].left[n] = xl * gl * alone;
                        own[i].right[n] = xr * gr * alone;
                    }
                    else
                        own[i].left[n] = 0.5f * (xl + xr) * level * alone;
                }
            }
            const float m = master.getNextValue();
            if (left != nullptr && right != nullptr)
            {
                left[n] = l * m;
                right[n] = r * m;
            }
        }
    }

private:
    static float toGain (float db) noexcept { return db <= kSilentDb ? 0.0f : juce::Decibels::decibelsToGain (db); }

    std::array<std::array<juce::SmoothedValue<float>, 2>, numSlots> gains;
    std::array<juce::SmoothedValue<float>, numSlots> levels; // a channel's level without its pan (a mono own output)
    std::array<juce::SmoothedValue<float>, numSlots> toMain; // 1 in the master, 0 on its own output
    juce::SmoothedValue<float> master;
    bool routesGiven = false;
};
} // namespace omega::rack
