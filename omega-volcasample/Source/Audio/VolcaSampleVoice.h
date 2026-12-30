#pragma once

#include "Audio/VolcaSampleParams.h"

#include <Audio/StateVariableFilter.h>
#include <Audio/SteppedSample.h>
#include <Audio/StereoSample.h>

#include <cmath>
#include <cstdint>
#include <span>

namespace omega::volcasample
{
// How the times of the envelopes lie on their knobs. A decay turned fully right does not fall at all.
constexpr float neverFalls = 0.996f;
inline float attackSeconds (float share) noexcept { return share <= 0.0f ? 0.0f : 0.001f * std::pow (3000.0f, share); } // to 3 s
inline float decaySeconds (float share) noexcept { return 0.012f * std::pow (800.0f, share); }                          // to 60 dB down: 12 ms to 10 s

// One rise and one fall.
class RiseAndFall
{
public:
    void start() noexcept { rising = true; value = 0.0f; }
    void stop() noexcept { rising = false; value = 0.0f; }
    void setTimes (float attack, float decay) noexcept
    {
        if (attack != attackShare)
        {
            attackShare = attack;
            const float seconds = attackSeconds (attack);
            rise = seconds <= 0.0f ? 1.0f : 1.0f / (seconds * (float) machineRate);
        }
        if (decay != decayShare)
        {
            decayShare = decay;
            fall = decay >= neverFalls ? 1.0f : std::exp (-6.9078f / (decaySeconds (decay) * (float) machineRate));
        }
    }
    float next() noexcept
    {
        if (rising)
        {
            value += rise;
            if (value >= 1.0f)
            {
                value = 1.0f;
                rising = false;
            }
            return value;
        }
        const float now = value;
        value *= fall;
        return now;
    }
    bool isOver() const noexcept { return ! rising && value < 1.0e-4f; }

private:
    float value = 0.0f, rise = 1.0f, fall = 1.0f, attackShare = -1.0f, decayShare = -1.0f;
    bool rising = false;
};

// One part: a 16-bit sample read at any speed with a straight line between its values and nothing done about what that adds. That,
// at 31.25 kHz, is where the original's grain comes from: slowed down a sample gets dull and buzzes, sped up it folds back.
class VolcaSampleVoice
{
public:
    // Where its knobs stand now. The three that can move within a step have been moved already.
    using Knobs = std::array<float, numPartKnobs>;

    void prepare() noexcept
    {
        for (auto* t : { &leftTail, &rightTail })
            t->prepare (machineRate);
        filter.prepare (machineRate);
        filter.setResonance (0.0f);
        filterShare = -1.0f;
        silence();
    }
    void silence() noexcept
    {
        data = {};
        sounding = joins = false;
        last = {};
        leftTail.reset();
        rightTail.reset();
        filter.reset();
    }

    void strike (std::span<const std::int16_t> sample, const Knobs& k, bool backwards, bool goesRound) noexcept
    {
        data = sample;
        reversed = backwards;
        looped = goesRound;
        sounding = data.size() > 1;
        joins = true; // whatever sounded before is let down under it
        age = 0;
        if (! sounding)
            return;
        const auto size = (double) data.size();
        first = std::floor ((double) k[start] * size);
        span = std::max (2.0, std::floor ((size - first) * (double) k[length]));
        place = 0.0;
        amp.start();
        pitch.start();
        filter.reset();
    }
    void stop() noexcept
    {
        joins = joins || sounding;
        sounding = false;
    }
    void letGo() noexcept { data = {}; stop(); } // its sample is going away
    bool isSounding() const noexcept { return sounding; }
    bool isEndless() const noexcept { return sounding && looped; }
    int samplesPlayed() const noexcept { return age; }

    StereoSample next (const Knobs& k) noexcept
    {
        StereoSample out;
        if (sounding)
        {
            ++age;
            amp.setTimes (k[ampAttack], k[ampDecay]);
            pitch.setTimes (k[pitchAttack], k[pitchDecay]);
            const float v = filtered (read(), k[hiCut]) * amp.next();
            const float loud = v * k[level] * k[level], angle = 0.785398163f * (1.0f + k[pan]);
            out = { loud * std::cos (angle), loud * std::sin (angle) };

            const float semitones = k[speed] + 48.0f * k[pitchAmount] * pitch.next();
            if (semitones != semitonesNow)
            {
                semitonesNow = semitones;
                step = std::exp2 ((double) semitones / 12.0);
            }
            place += step;
            if (place >= span)
            {
                if (looped)
                    place = std::fmod (place, span);
                else
                    stopAfter();
            }
            else if (amp.isOver())
                stopAfter();
        }
        if (joins)
        {
            joins = false;
            leftTail.cut (last.left - out.left);
            rightTail.cut (last.right - out.right);
        }
        out = { out.left + leftTail.next(), out.right + rightTail.next() };
        leftTail.watch (out.left);
        rightTail.watch (out.right);
        last = out;
        return out;
    }

private:
    void stopAfter() noexcept { sounding = false; joins = true; } // from the next sample on
    float valueAt (std::int64_t i) const noexcept
    {
        const auto whole = (std::int64_t) span;
        i = looped ? i % whole : std::min (i, whole - 1);
        return (float) data[(size_t) ((std::int64_t) first + (reversed ? whole - 1 - i : i))] * (1.0f / 32768.0f);
    }
    float read() const noexcept
    {
        const auto i = (std::int64_t) place;
        const float a = valueAt (i);
        return a + (float) (place - (double) i) * (valueAt (i + 1) - a);
    }
    // Two poles, with nothing at their corner. In the last of its travel the knob takes the filter out.
    float filtered (float in, float share) noexcept
    {
        if (share != filterShare)
        {
            filterShare = share;
            filter.setCutoff (60.0 * std::pow (14000.0 / 60.0, (double) share));
            filterMix = std::clamp ((1.0f - share) * 25.0f, 0.0f, 1.0f);
        }
        return in + filterMix * (filter.process (in).low - in);
    }

    std::span<const std::int16_t> data;
    double first = 0.0, span = 2.0, place = 0.0, step = 1.0; // span: how many values are played
    float semitonesNow = 0.0f, filterShare = -1.0f, filterMix = 0.0f;
    bool sounding = false, reversed = false, looped = false, joins = false;
    int age = 0;
    RiseAndFall amp, pitch;
    StateVariableFilter filter;
    CutTail leftTail, rightTail;
    StereoSample last;
};
} // namespace omega::volcasample
