#pragma once

#include "Audio/RackReturns.h"
#include "Modulation/RackCables.h"

#include <Audio/Effects/InsertPlace.h>
#include <Audio/Saturation.h>
#include <Audio/SwitchFade.h>

#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <atomic>
#include <cmath>
#include <vector>

namespace omega::rack
{
// The rack's mixer: one channel per OUT jack, mono or stereo, with level, pan, mute and solo, and a send to each of the
// three effects (RackReturns), into a stereo master with its own level and a ceiling that can be switched on. A send is
// taken after the channel's level and pan, from a channel on its own output too. Each channel has a place for an insert
// effect, before its level, and the master two, after its level and before the ceiling.
// Each channel goes to the master or, with OWN OUT on, to its own output instead, never both (docs/rack/design.md,
// "Outputs"); on its own output the level, pan, mute and solo still apply, the master does not. Moving between the two
// crossfades, so never clicks. Constant-power pan, scaled so a centred channel comes out at its own level on both sides (as
// an instrument's own plugin plays it); on a stereo channel PAN is a balance, turning one side down. Gains glide over a few
// milliseconds so moving a control never clicks. No JUCE parameters here: the processor reads them and hands the values
// over once per block.
class RackMixer
{
public:
    static constexpr float kSilentDb = -60.0f;

    struct ChannelSettings
    {
        float levelDb = 0.0f; // at or below kSilentDb the channel is off
        float pan = 0.0f;     // -1 left to +1 right
        bool mute = false, solo = false;
        std::array<float, RackReturns::numReturns> sendDb { kSilentDb, kSilentDb, kSilentDb };
    };

    void prepare (double sampleRate, int maxBlockSize = 512)
    {
        maxBlock = std::max (1, maxBlockSize);
        returns.prepare (sampleRate, maxBlock);
        for (auto& i : channelInserts)
            i.prepare (sampleRate, false);
        for (auto& i : masterInserts)
            i.prepare (sampleRate, true);
        for (auto& side : inserted)
            side.assign ((size_t) (numChannels * maxBlock), 0.0f);
        ceiling.prepare (sampleRate, 0.02);
        for (auto& channel : sends)
            for (auto& s : channel)
                s.prepare (sampleRate, 0.01);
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
        for (auto& channel : sends)
            for (auto& s : channel)
                s.snapTo (s.getTarget());
        returns.skipGlides();
    }

    void setSettings (const std::array<ChannelSettings, numChannels>& channels, float masterDb) noexcept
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
            for (size_t e = 0; e < c.sendDb.size(); ++e)
                sends[i][e].setTarget (toGain (c.sendDb[e]));
        }
        master.setTargetValue (toGain (masterDb));
    }

    void setCeiling (bool on) noexcept { ceilingOn = on; }

    // Which channels play on their own output (OWN OUT on and that output on in the host) rather than
    // in the master. The first call after prepare jumps there, so playback starts where it should.
    void setRoutes (const std::array<bool, numChannels>& ownOut) noexcept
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
    void process (std::array<ChannelInput, numChannels> channels, float* left, float* right,
                  std::array<OwnOutput, numChannels> own, int numSamples) noexcept
    {
        // In pieces no longer than the effects' buses.
        for (; numSamples > 0; numSamples -= maxBlock)
        {
            const int n = std::min (numSamples, maxBlock);
            processPiece (channels, left, right, own, n);
            for (auto& c : channels)
                c = { c.left + n, c.right + n };
            for (auto& o : own)
                o = { o.left != nullptr ? o.left + n : nullptr, o.right != nullptr ? o.right + n : nullptr };
            left = left != nullptr ? left + n : nullptr;
            right = right != nullptr ? right + n : nullptr;
        }
    }

    RackReturns returns;
    static constexpr int numMasterInserts = 2;
    std::array<omega::InsertPlace, numChannels> channelInserts;
    std::array<omega::InsertPlace, numMasterInserts> masterInserts;

    // For the mixer page's meters: channels after level, pan, mute and solo; the main out as it leaves; and whether the
    // ceiling has held a peak down since last asked.
    std::array<omega::PeakHold, numChannels> channelPeaks;
    omega::PeakHold masterPeak;
    bool takeCeilingHeld() noexcept { return ceilingHeld.exchange (false, std::memory_order_relaxed); }

private:
    void processPiece (std::array<ChannelInput, numChannels> channels, float* left, float* right,
                       const std::array<OwnOutput, numChannels>& own, int numSamples) noexcept
    {
        const bool hasMain = left != nullptr && right != nullptr;
        for (size_t i = 0; i < channels.size(); ++i)
            if (! channelInserts[i].isIdle())
            {
                float* l = inserted[0].data() + i * (size_t) maxBlock;
                float* r = inserted[1].data() + i * (size_t) maxBlock;
                std::copy (channels[i].left, channels[i].left + numSamples, l);
                std::copy (channels[i].right, channels[i].right + numSamples, r);
                channelInserts[i].process (l, r, numSamples);
                channels[i] = { l, r };
            }
        std::array<std::array<float*, 2>, RackReturns::numReturns> bus {}; // null: no channel sends there in this piece
        std::array<std::array<bool, RackReturns::numReturns>, numChannels> sending {};
        bool anySends = false;
        for (size_t i = 0; i < channels.size(); ++i)
            for (size_t e = 0; e < bus.size(); ++e)
            {
                auto& s = sends[i][e];
                sending[i][e] = s.getTarget() > 0.0f || s.getCurrent() > 1.0e-5f;
                if (! sending[i][e])
                    s.snapTo (0.0f);
                else if (bus[e][0] == nullptr)
                    bus[e] = returns.busFor ((int) e, numSamples);
                anySends = anySends || sending[i][e];
            }

        std::array<std::array<float, 2>, numChannels> peaks {};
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
                peaks[i][0] = std::max (peaks[i][0], std::abs (xl * gl));
                peaks[i][1] = std::max (peaks[i][1], std::abs (xr * gr));
                if (anySends)
                    for (size_t e = 0; e < bus.size(); ++e)
                        if (sending[i][e])
                        {
                            const float s = sends[i][e].next();
                            bus[e][0][n] += xl * gl * s;
                            bus[e][1][n] += xr * gr * s;
                        }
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
            if (hasMain)
            {
                left[n] = l;
                right[n] = r;
            }
        }
        for (size_t i = 0; i < peaks.size(); ++i)
            channelPeaks[i].raise (peaks[i][0], peaks[i][1]);

        returns.process (left, right, numSamples);

        for (int n = 0; n < numSamples; ++n)
        {
            const float m = master.getNextValue();
            if (hasMain)
            {
                left[n] *= m;
                right[n] *= m;
            }
        }
        if (hasMain)
            for (auto& i : masterInserts)
                i.process (left, right, numSamples);

        float peakLeft = 0.0f, peakRight = 0.0f;
        bool held = false;
        for (int n = 0; n < numSamples; ++n)
        {
            const float c = ceiling.next (ceilingOn);
            if (! hasMain)
                continue;
            for (float* side : { left + n, right + n })
            {
                if (c > 0.0f)
                {
                    const float under = omega::softClip (*side);
                    held = held || std::abs (*side) > 1.06f * std::abs (under); // by half a decibel or more
                    *side += (under - *side) * c;
                }
            }
            peakLeft = std::max (peakLeft, std::abs (left[n]));
            peakRight = std::max (peakRight, std::abs (right[n]));
        }
        masterPeak.raise (peakLeft, peakRight);
        if (held)
            ceilingHeld.store (true, std::memory_order_relaxed);
    }

    static float toGain (float db) noexcept { return db <= kSilentDb ? 0.0f : juce::Decibels::decibelsToGain (db); }

    std::array<std::array<juce::SmoothedValue<float>, 2>, numChannels> gains;
    std::array<juce::SmoothedValue<float>, numChannels> levels; // a channel's level without its pan (a mono own output)
    std::array<juce::SmoothedValue<float>, numChannels> toMain; // 1 in the master, 0 on its own output
    juce::SmoothedValue<float> master;
    std::array<std::array<omega::Smoother, RackReturns::numReturns>, numChannels> sends;
    std::array<std::vector<float>, 2> inserted; // each channel's sound after its insert
    omega::SwitchFade ceiling;
    std::atomic<bool> ceilingHeld { false };
    bool ceilingOn = false;
    int maxBlock = 512;
    bool routesGiven = false;
};
} // namespace omega::rack
