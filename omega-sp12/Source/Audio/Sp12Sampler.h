#pragma once

#include "Audio/Sp12Circuit.h"

#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

namespace omega::sp12
{
// The filter in front of the converter: three stages of three op-amps and a pole. Level to 12 kHz, 44 dB down at 16.
class InputFilter
{
public:
    void prepare (double sampleRate) noexcept
    {
        constexpr double w = 6.283185307179586 * 12500.0;
        half = std::tan (0.5 * w / sampleRate) / w; // of a sample's time, right at the filter's edge
        reset();
    }
    void reset() noexcept
    {
        high.fill (0.0);
        band.fill (0.0);
        low.fill (0.0);
        pole = lastIn = 0.0;
    }
    float process (float in) noexcept
    {
        double v = in;
        for (std::size_t i = 0; i < stages.size(); ++i)
        {
            const auto& s = stages[i];
            const double a = half * 1.0e6 / s.integrator, q = half * 1.0e6 / s.damping; // kilohms and 1000 pF
            const double b = (band[i] * (1.0 - q) - a * (high[i] - v - low[i] + a * band[i])) / (1.0 + q + a * a);
            low[i] -= a * (band[i] + b);
            band[i] = b;
            high[i] = -v - low[i];
            v = 10.0 * (high[i] / s.fromHigh + band[i] / s.fromBand + low[i] / s.fromLow);
        }
        constexpr double feedback = 31.6, level = 0.871; // kilohms; and what brings it back to where it came in
        v *= feedback / 10.0;
        const double c = half * 1.0e6 / feedback;
        pole = (pole * (1.0 - c) + c * (v + lastIn)) / (1.0 + c);
        lastIn = v;
        return (float) (level * pole);
    }

private:
    struct Stage { double integrator, damping, fromHigh, fromBand, fromLow; };
    static constexpr std::array<Stage, 3> stages {{ { 19.1, 21.0, 107.0, 118.0, 14.7 }, { 13.3, 43.2, 124.0, 402.0, 47.5 }, { 12.1, 162.0, 6.9, 82.5, 3.92 } }};
    std::array<double, 3> high {}, band {}, low {};
    double half = 5.0e-6, pole = 0.0, lastIn = 0.0;
};

// SAMPLE: listens to the input, and once it is armed and loud enough, or told to, writes it down as the original does, 12 bits
// at the machine's own rate. What it has written waits for the processor to fetch it.
class Sp12Sampler
{
public:
    static constexpr int longest = (int) (2.5 * circuit::machineRate);
    enum class State { idle, armed, sampling, done };

    void prepare (double sampleRate)
    {
        written.assign ((std::size_t) longest, 0);
        filter.prepare (sampleRate);
        perSample = circuit::machineRate / sampleRate;
        fall = (float) std::exp (-1.0 / (0.12 * sampleRate));
        holdFor = (int) (0.9 * sampleRate);
        before = now = loud = held = 0.0f;
        phase = 0.0;
        holdLeft = 0;
        if (state != State::done)
            state = State::idle;
    }

    // ---- Audio thread
    void arm (int mostValues, float newThreshold) noexcept { begin (State::armed, mostValues, newThreshold); }
    void force (int mostValues) noexcept { begin (State::sampling, mostValues, 0.0f); }
    void stop() noexcept
    {
        if (state == State::sampling && length > 0)
            state.store (State::done, std::memory_order_release);
        else if (state != State::done)
            state = State::idle;
    }
    void take (float in) noexcept // once an engine sample; 1 is as much as it can write down
    {
        before = now;
        now = filter.process (in);
        const float size = std::fabs (now);
        loud = size > loud ? size : loud * fall;
        if (size >= held || --holdLeft <= 0)
        {
            held = size >= held ? size : loud;
            holdLeft = holdFor;
        }
        phase += perSample;
        if (phase < 1.0)
            return;
        phase -= 1.0;
        const float value = now + (float) (phase / perSample) * (before - now);
        if (state == State::armed && std::fabs (value) >= threshold)
            state = State::sampling;
        if (state != State::sampling)
            return;
        tooLoud = tooLoud || std::fabs (value) >= 1.0f;
        written[(std::size_t) length++] = (std::int16_t) (circuit::twelveBits (value) * 32768.0f);
        if (length >= most)
            state.store (State::done, std::memory_order_release);
    }
    State stateNow() const noexcept { return state.load (std::memory_order_acquire); }
    float level() const noexcept { return loud; }
    float peak() const noexcept { return held; }
    bool wasTooLoud() const noexcept { return tooLoud; }

    // ---- The processor's timer: what was written, once it is done; fetched() lets it go.
    std::vector<std::int16_t> recording() const { return { written.begin(), written.begin() + length }; }
    void fetched() noexcept { state.store (State::idle, std::memory_order_release); }

private:
    void begin (State s, int values, float newThreshold) noexcept
    {
        if (state == State::done || values <= 0)
            return; // the last one has not been fetched
        most = std::min (values, (int) written.size());
        threshold = newThreshold;
        length = 0;
        tooLoud = false;
        state = most > 0 ? s : State::idle;
    }
    std::vector<std::int16_t> written;
    InputFilter filter;
    std::atomic<State> state { State::idle };
    double perSample = 0.25, phase = 0.0;
    float before = 0.0f, now = 0.0f, loud = 0.0f, held = 0.0f, fall = 0.999f, threshold = 0.0f;
    int length = 0, most = 0, holdFor = 0, holdLeft = 0;
    bool tooLoud = false;
};
} // namespace omega::sp12
