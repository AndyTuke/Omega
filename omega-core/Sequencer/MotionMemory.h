#pragma once

#include <Sequencer/DrumSequencer.h>

#include <memory>

namespace omega
{
// Where a knob goes on each step: 0 where it is left alone, else 1 to 128 for its travel from one end to the other.
using MotionRow = std::array<std::uint8_t, DrumPattern::maxSteps>;
constexpr std::uint8_t motionOf (float share) noexcept { return (std::uint8_t) (1.5f + 127.0f * std::clamp (share, 0.0f, 1.0f)); }
constexpr float shareOfMotion (std::uint8_t value) noexcept { return (float) (value - 1) / 127.0f; }

// The recorded knob movements that belong to a DrumSequencer's patterns: for each pattern and voice a row of steps for every
// lane. A lane is a knob, or where a knob that moves within its step ends up. Any thread may read and write it at any time.
class MotionMemory
{
public:
    static constexpr int maxSteps = DrumPattern::maxSteps;

    MotionMemory (int patternCount, int voiceCount, int laneCount)
        : patterns (patternCount), voices (voiceCount), lanes (laneCount), values (std::make_unique<std::atomic<std::uint8_t>[]> ((std::size_t) (patternCount * voiceCount * laneCount * maxSteps))),
          silent (std::make_unique<std::atomic<bool>[]> ((std::size_t) (patternCount * voiceCount))) {}

    int numPatterns() const noexcept { return patterns; }
    int numVoices() const noexcept { return voices; }
    int numLanes() const noexcept { return lanes; }

    std::uint8_t move (int pattern, int voice, int lane, int step) const noexcept { return at (pattern, voice, lane, step).load (std::memory_order_relaxed); }
    void setMove (int pattern, int voice, int lane, int step, std::uint8_t value) noexcept { at (pattern, voice, lane, step).store (std::min<std::uint8_t> (value, 128), std::memory_order_relaxed); }

    MotionRow row (int pattern, int voice, int lane) const noexcept
    {
        MotionRow r;
        for (int i = 0; i < maxSteps; ++i)
            r[(std::size_t) i] = move (pattern, voice, lane, i);
        return r;
    }
    void setRow (int pattern, int voice, int lane, const MotionRow& r) noexcept
    {
        for (int i = 0; i < maxSteps; ++i)
            setMove (pattern, voice, lane, i, r[(std::size_t) i]);
    }

    // Whether what is recorded plays: MOTION ON/OFF.
    bool isOn (int pattern, int voice) const noexcept { return ! silent[(std::size_t) (pattern * voices + voice)].load (std::memory_order_relaxed); }
    void setOn (int pattern, int voice, bool on) noexcept { silent[(std::size_t) (pattern * voices + voice)].store (! on, std::memory_order_relaxed); }

    void clear (int pattern, int voice) noexcept
    {
        for (int l = 0; l < lanes; ++l)
            setRow (pattern, voice, l, {});
    }
    void clearAll() noexcept
    {
        for (int p = 0; p < patterns; ++p)
            for (int v = 0; v < voices; ++v)
                clear (p, v);
    }
    bool hasMoves (int pattern, int voice) const noexcept
    {
        for (int l = 0; l < lanes; ++l)
            if (hasMoves (pattern, voice, l))
                return true;
        return false;
    }
    bool hasMoves (int pattern, int voice, int lane) const noexcept
    {
        for (int i = 0; i < maxSteps; ++i)
            if (move (pattern, voice, lane, i) != 0)
                return true;
        return false;
    }
    void copy (int from, int to) noexcept
    {
        for (int v = 0; v < voices; ++v)
        {
            setOn (to, v, isOn (from, v));
            for (int l = 0; l < lanes; ++l)
                setRow (to, v, l, row (from, v, l));
        }
    }
    void shift (int pattern, int length, int way) noexcept // as DrumPattern's
    {
        for (int v = 0; v < voices; ++v)
            for (int l = 0; l < lanes; ++l)
            {
                auto r = row (pattern, v, l);
                DrumPattern::shiftRow (r, length, way);
                setRow (pattern, v, l, r);
            }
    }
    // The steps from length on as those before it: for a pattern made twice as long.
    void repeat (int pattern, int length) noexcept
    {
        for (int v = 0; v < voices; ++v)
            for (int l = 0; l < lanes; ++l)
                for (int i = 0; i < length && i + length < maxSteps; ++i)
                    setMove (pattern, v, l, i + length, move (pattern, v, l, i));
    }

private:
    std::atomic<std::uint8_t>& at (int pattern, int voice, int lane, int step) const noexcept
    {
        return values[(std::size_t) ((((std::clamp (pattern, 0, patterns - 1) * voices + voice) * lanes) + lane) * maxSteps + step)];
    }

    int patterns, voices, lanes;
    std::unique_ptr<std::atomic<std::uint8_t>[]> values;
    std::unique_ptr<std::atomic<bool>[]> silent;
};
} // namespace omega
