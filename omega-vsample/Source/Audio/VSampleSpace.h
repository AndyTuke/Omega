#pragma once

#include "Audio/VSampleParams.h"

#include <Audio/StateVariableFilter.h>
#include <Audio/StereoSample.h>
#include <Audio/SwitchFade.h>

#include <array>
#include <cmath>
#include <vector>

namespace omega::vsample
{
// A small, dark metal tank, as a cheap digital reverb of few delays makes it: they are short and far apart, so it rings instead of
// spreading. All of it at the machine's rate, which has no top octave to give it.
class TankReverb
{
public:
    void prepare()
    {
        for (size_t i = 0; i < spreads.size(); ++i)
            spreads[i].assign ((size_t) spreadLengths[i], 0.0f);
        for (size_t i = 0; i < lines.size(); ++i)
            lines[i].assign ((size_t) lineLengths[i], 0.0f);
        spreadAt = {};
        lineAt = {};
        dark = {};
        softened = 0.0f;
    }

    StereoSample next (float in) noexcept
    {
        softened += 0.62f * (in - softened); // about 5 kHz
        float x = softened;
        for (size_t i = 0; i < spreads.size(); ++i)
        {
            auto& cell = spreads[i][spreadAt[i]];
            const float out = cell - 0.62f * x;
            cell = x + 0.62f * out;
            x = out;
            spreadAt[i] = (spreadAt[i] + 1) % spreads[i].size();
        }
        std::array<float, 4> o {};
        for (size_t i = 0; i < o.size(); ++i)
            o[i] = dark[i] += 0.42f * (lines[i][lineAt[i]] - dark[i]); // each time round it loses its top, from about 2.7 kHz
        // Each line hears all four, turned so that nothing is gained or lost but by the share.
        const float a = o[0] + o[1], b = o[0] - o[1], c = o[2] + o[3], d = o[2] - o[3];
        const std::array<float, 4> mixed { a + c, b + d, a - c, b - d };
        for (size_t i = 0; i < o.size(); ++i)
        {
            lines[i][lineAt[i]] = x + 0.5f * shares[i] * mixed[i];
            lineAt[i] = (lineAt[i] + 1) % lines[i].size();
        }
        return { 0.75f * (o[0] - o[2]) + 0.35f * o[1], 0.75f * (o[1] - o[3]) + 0.35f * o[2] };
    }

private:
    static constexpr std::array<int, 3> spreadLengths { 97, 211, 337 };          // 3 to 11 ms
    static constexpr std::array<int, 4> lineLengths { 419, 563, 743, 881 };     // 13 to 28 ms
    static constexpr std::array<float, 4> shares { 0.89f, 0.86f, 0.82f, 0.79f }; // together about 0.8 s
    std::array<std::vector<float>, 3> spreads;
    std::array<std::vector<float>, 4> lines;
    std::array<size_t, 3> spreadAt {};
    std::array<size_t, 4> lineAt {}; // of the value about to come out, and be written over
    std::array<float, 4> dark {};
    float softened = 0.0f;
};

// The analogue isolator behind the converter: the lows, the middle and the highs apart, the outer two turned up to twice as loud or
// right out. With both knobs in the middle the sound goes past it.
class Isolator
{
public:
    void prepare (double sampleRate) noexcept
    {
        for (auto& c : channels)
            for (auto* f : { &c.lowA, &c.lowB, &c.restA, &c.restB, &c.midA, &c.midB, &c.highA, &c.highB, &c.turnA })
            {
                f->prepare (sampleRate);
                f->setResonance (0.0f);
                f->setCutoff (f == &c.lowA || f == &c.lowB || f == &c.restA || f == &c.restB ? lowCorner : highCorner);
            }
        past.prepare (sampleRate);
    }
    static float gainOf (float knob) noexcept { return knob >= 0.0f ? 1.0f + knob : (1.0f + knob) * (1.0f + knob); }

    StereoSample next (StereoSample in, float bassKnob, float trebleKnob) noexcept
    {
        const bool used = std::fabs (bassKnob) > 0.004f || std::fabs (trebleKnob) > 0.004f;
        const float share = past.next (used), low = gainOf (bassKnob), high = gainOf (trebleKnob);
        const auto side = [&] (Channel& c, float x)
        {
            const float lows = c.lowB.process (c.lowA.process (x).low).low, rest = c.restB.process (c.restA.process (x).high).high;
            const float mids = c.midB.process (c.midA.process (rest).low).low, highs = c.highB.process (c.highA.process (rest).high).high;
            const auto t = c.turnA.process (lows); // the lows turned as the other two are by parting them, or they would not add up
            const float turned = t.low - turnBand * t.band + t.high;
            return x + share * (low * turned + mids + high * highs - x);
        };
        return { side (channels[0], in.left), side (channels[1], in.right) };
    }

private:
    static constexpr double lowCorner = 300.0, highCorner = 3000.0;
    static constexpr float turnBand = 1.0f;
    struct Channel { StateVariableFilter lowA, lowB, restA, restB, midA, midB, highA, highB, turnA; };
    std::array<Channel, 2> channels;
    SwitchFade past;
};
} // namespace omega::vsample
