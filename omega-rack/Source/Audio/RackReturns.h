#pragma once

#include <Audio/Effects/ModulationEffect.h>
#include <Audio/Effects/Reverb.h>
#include <Audio/PeakHold.h>

#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <cmath>

namespace omega::rack
{
// The rack's three effects and the channels they come back on: modulation, then delay, then reverb, so each can also feed
// the ones after it. The mixer adds what the channels send onto the buses here, then asks for the result. An effect with
// nothing to do sleeps and costs nothing (docs/design-plugin-family.md, "Effects, and the rack's mixer page").
class RackReturns
{
public:
    enum Which { modulation, delay, reverb, numReturns };
    static constexpr float kSilentDb = -60.0f;

    struct Settings
    {
        struct Strip { float levelDb = 0.0f, pan = 0.0f; bool mute = false; };
        std::array<Strip, numReturns> strips {};
        float modulationToDelayDb = kSilentDb, modulationToReverbDb = kSilentDb, delayToReverbDb = kSilentDb;
        omega::ModulationEffect::Settings modulation;
        omega::StereoDelay::Settings delay;
        omega::Reverb::Settings reverb;
    };

    void prepare (double sampleRate, int maxBlockSize)
    {
        theModulation.prepare (sampleRate);
        theDelay.prepare (sampleRate, 6.0);
        theReverb.prepare (sampleRate, maxBlockSize);
        for (auto& r : returns)
        {
            for (auto& side : r.bus)
                side.assign ((size_t) maxBlockSize, 0.0f);
            r.fed = r.awake = false;
            for (auto* g : { &r.left, &r.right })
                g->prepare (sampleRate, 0.01);
        }
        for (auto& f : feeds)
            f.prepare (sampleRate, 0.01);
    }

    void set (const Settings& s) noexcept
    {
        settings = s;
        for (size_t i = 0; i < returns.size(); ++i)
        {
            const auto& strip = s.strips[i];
            const float gain = strip.mute ? 0.0f : toGain (strip.levelDb);
            const float angle = (juce::jlimit (-1.0f, 1.0f, strip.pan) + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
            returns[i].left.setTarget (gain * juce::MathConstants<float>::sqrt2 * std::cos (angle));
            returns[i].right.setTarget (gain * juce::MathConstants<float>::sqrt2 * std::sin (angle));
        }
        feedTo = { toGain (s.modulationToDelayDb), toGain (s.modulationToReverbDb), toGain (s.delayToReverbDb) };
        for (size_t f = 0; f < feeds.size(); ++f)
            feeds[f].setTarget (feedTo[f]);
        theModulation.set (s.modulation);
        theDelay.set (s.delay);
        theReverb.set (s.reverb);
    }

    // Jump to the settings last given: playback starts where the mixer stands.
    void skipGlides() noexcept
    {
        set (settings);
        for (auto& r : returns)
        {
            r.left.snapTo (r.left.getTarget());
            r.right.snapTo (r.right.getTarget());
        }
        for (size_t f = 0; f < feeds.size(); ++f)
            feeds[f].snapTo (feedTo[f]);
    }

    // Where a channel adds what it sends, for this block; silent the first time it is asked for in a block.
    std::array<float*, 2> busFor (int which, int numSamples) noexcept
    {
        auto& r = returns[(size_t) which];
        if (! std::exchange (r.fed, true))
            for (auto& side : r.bus)
                std::fill_n (side.begin(), numSamples, 0.0f);
        return { r.bus[0].data(), r.bus[1].data() };
    }

    // Runs the effects on what was sent, adds them to left and right (null: there is no main out), and empties the buses.
    void process (float* left, float* right, int numSamples) noexcept
    {
        for (int i = 0; i < numReturns; ++i)
        {
            auto& r = returns[(size_t) i];
            const bool ran = run (i, numSamples);
            r.fed = false;
            if (! ran)
            {
                r.left.snapTo (r.left.getTarget()); // it is silent: nothing to glide
                r.right.snapTo (r.right.getTarget());
                continue;
            }
            if (i == modulation)
            {
                feed (0, r, delay, numSamples);
                feed (1, r, reverb, numSamples);
            }
            else if (i == delay)
                feed (2, r, reverb, numSamples);

            float peakLeft = 0.0f, peakRight = 0.0f;
            for (int n = 0; n < numSamples; ++n)
            {
                const float l = r.bus[0][(size_t) n] * r.left.next(), x = r.bus[1][(size_t) n] * r.right.next();
                peakLeft = std::max (peakLeft, std::abs (l));
                peakRight = std::max (peakRight, std::abs (x));
                if (left != nullptr && right != nullptr)
                {
                    left[n] += l;
                    right[n] += x;
                }
            }
            peaks[(size_t) i].raise (peakLeft, peakRight);
        }
    }

    bool isAsleep (int which) const noexcept { return ! returns[(size_t) which].awake; }

    std::array<omega::PeakHold, numReturns> peaks; // after level, pan and mute; read by the mixer page

private:
    struct Return
    {
        std::vector<float> bus[2];
        omega::Smoother left, right;
        bool fed = false, awake = false; // something was sent in this block; the effect is running
        int quietFor = 0;
    };

    static float toGain (float db) noexcept { return db <= kSilentDb ? 0.0f : juce::Decibels::decibelsToGain (db); }

    // The effect on its bus, in place. False when it slept and nothing woke it.
    bool run (int which, int numSamples) noexcept
    {
        auto& r = returns[(size_t) which];
        float sent = r.fed ? loudest (r, numSamples) : 0.0f;
        if (! std::isfinite (sent)) // one bad number would stay in an echo for good
            sent = 0.0f, r.fed = false;
        if (sent <= 0.0f && ! r.awake)
            return false;
        if (! r.fed)
            busFor (which, numSamples);
        if (! std::exchange (r.awake, true))
            startClean (which);

        float* l = r.bus[0].data();
        float* x = r.bus[1].data();
        int gap = 0;
        switch (which)
        {
            case modulation: theModulation.process (l, x, numSamples); gap = theModulation.longestGap(); break;
            case delay:
                for (int n = 0; n < numSamples; ++n)
                    theDelay.tick (l[n], x[n]);
                gap = theDelay.longestGap();
                break;
            default: theReverb.process (l, x, numSamples); gap = theReverb.longestGap(); break;
        }

        const float made = loudest (r, numSamples);
        if (! std::isfinite (made))
        {
            r.fed = false;
            busFor (which, numSamples);
            startClean (which);
        }
        r.quietFor = sent > 0.0f || made > 1.0e-5f ? 0 : r.quietFor + numSamples;
        r.awake = r.quietFor <= gap;
        return true;
    }

    // The loudest sample on a bus; not a number if any of them is none.
    static float loudest (const Return& r, int numSamples) noexcept
    {
        float most = 0.0f, sum = 0.0f;
        for (const auto& side : r.bus)
            for (int n = 0; n < numSamples; ++n)
            {
                most = std::max (most, std::abs (side[(size_t) n]));
                sum += side[(size_t) n] * 0.0f; // stays 0 unless one is not finite
            }
        return most + sum;
    }

    // Empty, and at its settings at once.
    void startClean (int which) noexcept
    {
        returns[(size_t) which].quietFor = 0;
        switch (which)
        {
            case modulation: theModulation.reset(); theModulation.set (settings.modulation); break;
            case delay: theDelay.reset(); theDelay.set (settings.delay); break;
            default: theReverb.reset(); theReverb.set (settings.reverb); break;
        }
    }

    // From one return into a later one, before its own level.
    void feed (size_t f, const Return& from, int to, int numSamples) noexcept
    {
        auto& gain = feeds[f];
        if (feedTo[f] <= 0.0f && gain.getCurrent() < 1.0e-5f)
        {
            gain.snapTo (0.0f);
            return;
        }
        const auto bus = busFor (to, numSamples);
        for (int n = 0; n < numSamples; ++n)
        {
            const float g = gain.next();
            bus[0][n] += from.bus[0][(size_t) n] * g;
            bus[1][n] += from.bus[1][(size_t) n] * g;
        }
    }

    omega::ModulationEffect theModulation;
    omega::StereoDelay theDelay;
    omega::Reverb theReverb;
    std::array<Return, numReturns> returns;
    std::array<omega::Smoother, 3> feeds; // modulation to delay, modulation to reverb, delay to reverb
    std::array<float, 3> feedTo {};
    Settings settings;
};
} // namespace omega::rack
