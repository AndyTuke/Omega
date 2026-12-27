#pragma once

#include <Audio/MuLaw.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <span>

namespace omega
{
// A sound played from a memory chip as early drum machines did it: a counter steps through the bytes at the speed of
// its own clock, and the converter holds each value until the next. Nothing smooths the steps, so a slower clock is
// lower in pitch and rougher at once. Only the engine's own sample grid is hidden: each step's edge is placed between
// samples (a two-point polyBLEP), which costs one sample of delay.
template <float (*decode) (std::uint8_t) noexcept = mulaw::decode>
class SteppedSampleOf
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        reset();
    }

    void reset() noexcept
    {
        data = {};
        position = 0;
        phase = 0.0;
        held = waiting = 0.0f;
        sounding = false;
    }

    // Plays from the first byte. A sound already playing stops dead: give the output's last value to a CutTail.
    void start (std::span<const std::uint8_t> newData) noexcept
    {
        reset();
        data = newData;
        sounding = ! data.empty();
    }

    // How far a sample-and-hold gets towards each new value before the next: 1 all the way.
    void setSettling (float share) noexcept { settling = share; }

    bool isSounding() const noexcept { return sounding; }
    int stepsPlayed() const noexcept { return (int) position; } // what the counter shows

    float next (double clockHz) noexcept
    {
        if (! sounding)
            return 0.0f;

        const double perSample = clockHz / sampleRate;
        float before = waiting, now = 0.0f; // the last sample, and what to add to this one
        phase += perSample;
        while (phase >= 1.0 && sounding)
        {
            phase -= 1.0;
            const float value = position < data.size() ? decode (data[position]) : 0.0f;
            const float step = settling * (value - held);
            const float since = (float) std::min (1.0, phase / perSample); // how long ago the edge was, in samples
            before += 0.5f * since * since * step;
            now -= 0.5f * (1.0f - since) * (1.0f - since) * step;
            held += step;

            // After the last byte, until a slow sample-and-hold has come to rest.
            if (position < data.size())
                ++position;
            else if (std::fabs (held) < 1.0e-5f)
                sounding = false;
        }
        waiting = sounding ? held + now : 0.0f;
        return before;
    }

private:
    std::span<const std::uint8_t> data;
    std::size_t position = 0;
    double sampleRate = 96000.0, phase = 0.0;
    float held = 0.0f, waiting = 0.0f, settling = 1.0f;
    bool sounding = false;
};

using SteppedSample = SteppedSampleOf<>; // in the companded code of most of them

// Takes the click out of a sound cut off in the middle: its last value, let down to nothing over a millisecond or two. Shown
// the sound as it goes (watch), it also carries on the way that was moving, or a loud low drum would leave a corner.
class CutTail
{
public:
    void prepare (double sampleRate, double seconds = 0.002) noexcept
    {
        turn = (float) (3.141592653589793 / (seconds * sampleRate));
        follow = (float) (1.0 - std::exp (-1.0 / (0.0004 * sampleRate)));
        slowing = (float) std::exp (-1.0 / (0.0006 * sampleRate));
        reset();
    }
    void reset() noexcept { from = behind = slope = 0.0f; angle = done; }
    void watch (float value) noexcept { slope = follow * (value - behind); behind += slope; }
    void cut (float lastValue) noexcept
    {
        from = lastValue;
        angle = 0.0f;
        moving = slope;
        behind = slope = 0.0f;
    }

    float next() noexcept
    {
        if (angle >= done)
            return 0.0f;
        angle += turn;
        from += moving;
        moving *= slowing;
        return angle >= done ? 0.0f : from * 0.5f * (1.0f + std::cos (angle));
    }

private:
    static constexpr float done = 3.1415927f;
    float from = 0.0f, angle = done, turn = 0.01f, follow = 0.03f, slowing = 0.98f, behind = 0.0f, slope = 0.0f, moving = 0.0f;
};
} // namespace omega
