#pragma once

#include "Audio/Sp12Filters.h"

#include <Audio/StepHold.h>
#include <Audio/SteppedSample.h>

#include <cstdint>
#include <span>

namespace omega::sp12
{
// What a channel is asked to play: 12 bits of each value count. It runs from start to end; a loop is the last part, gone
// through again and again.
struct Blow
{
    std::span<const std::int16_t> recording;
    int start = 0, end = 0, loop = 0;
    double speed = 1.0;          // values a tick of the machine: 1 is as recorded
    float level = 1.0f;          // 0 to 1
    float decaySeconds = 0.0f;   // to 60 dB down; 0: only the recording's own
};

// One of the eight channels, one sound at a time. At every tick of the machine the nearest value is fetched, whatever the
// pitch: none in between is worked out, so a sound tuned away from its own pitch rings in a way of its own. The level sits in
// eight bits and is looked after 833 times a second, which is how a sound dies away: in small steps.
class Sp12Channel
{
public:
    void prepare (double sampleRate, int number) noexcept
    {
        perSample = circuit::machineRate / sampleRate;
        channel = number;
        levelEvery = (int) (circuit::levelStepSeconds * circuit::machineRate + 0.5);
        dynamic.prepare (sampleRate);
        if (number >= 2 && number < 6)
            fixed.prepare (sampleRate, circuit::fixedFilters[number - 2]);
        tail.prepare (sampleRate, 0.003);
        silence();
    }
    void silence() noexcept
    {
        recording = {};
        sounding = false;
        steps.reset();
        phase = 0.0;
        last = 0.0f;
        dynamic.reset();
        fixed.reset();
        tail.reset();
        drain = 0;
    }

    void strike (const Blow& b) noexcept
    {
        join();
        recording = b.recording;
        end = std::min (b.end, (int) recording.size());
        place = std::clamp (b.start, 0, std::max (0, end - 1));
        loop = std::min (b.loop, end);
        speed = b.speed;
        level = b.level;
        fall = b.decaySeconds > 0.0f ? std::exp (-6.9078f * (float) circuit::levelStepSeconds / b.decaySeconds) : 1.0f;
        setRegister();
        untilLevel = levelEvery;
        sounding = end > 0 && loudness > 0.0f;
        phase = 1.0; // its first value is there at once
        if (channel < 2)
            dynamic.strike();
    }
    void stop() noexcept
    {
        if (sounding)
        {
            join();
            sounding = false;
        }
    }
    void letGo (std::span<const std::int16_t> leaving) noexcept // that recording is going away
    {
        if (recording.data() == leaving.data())
        {
            stop();
            recording = {};
        }
    }
    bool isSounding() const noexcept { return sounding; }
    bool isEndless() const noexcept { return sounding && loop > 0 && fall >= 1.0f; }
    float value() const noexcept { return last; }

    float next() noexcept
    {
        if (! sounding && drain == 0)
            return last = tail.next();
        steps.begin();
        phase += perSample;
        while (phase >= 1.0)
        {
            phase -= 1.0;
            steps.stepTo (fetch(), (float) std::min (1.0, phase / perSample));
        }
        float v = filtered (steps.end());
        // Once the recording is over its filter rings out, and then there is nothing more to work out.
        if (! sounding)
            --drain;
        v += tail.next();
        tail.watch (v);
        return last = v;
    }

private:
    static constexpr int drainSamples = 2048;

    // A new sound takes the channel over in the middle of another: what was heard is let down under it.
    void join() noexcept
    {
        if (sounding || drain > 0)
            tail.cut (last);
        steps.reset();
        fixed.reset();
        dynamic.reset();
        drain = 0;
    }
    void setRegister() noexcept { loudness = (float) (int) (255.0f * std::min (level, 1.0f) + 0.5f) / 255.0f; }
    float fetch() noexcept
    {
        if (! sounding)
            return 0.0f;
        const float v = (float) (recording[(std::size_t) place] >> 4) * (1.0f / 2048.0f) * loudness;
        place += speed;
        if (place >= (double) end)
        {
            if (loop > 0)
                place = end - loop + std::fmod (place - (end - loop), (double) loop);
            else
                over();
        }
        if (--untilLevel <= 0)
        {
            untilLevel = levelEvery;
            level *= fall;
            setRegister();
            if (loudness <= 0.0f)
                over();
        }
        return v;
    }
    void over() noexcept
    {
        sounding = false;
        drain = drainSamples;
    }
    float filtered (float v) noexcept
    {
        return channel < 2 ? dynamic.process (v) : channel < 6 ? fixed.process (v) : v;
    }

    std::span<const std::int16_t> recording;
    double perSample = 0.25, phase = 0.0, place = 0.0, speed = 1.0;
    float level = 0.0f, loudness = 0.0f, fall = 1.0f, last = 0.0f;
    int channel = 0, end = 0, loop = 0, levelEvery = 31, untilLevel = 31, drain = 0;
    bool sounding = false;
    StepHold steps;
    DynamicFilter dynamic;
    FixedFilter fixed;
    CutTail tail;
};
} // namespace omega::sp12
