#pragma once

#include "Audio/VolcaSampleParams.h"

#include <Audio/StateVariableFilter.h>
#include <Audio/StereoSample.h>
#include <Audio/SwitchFade.h>
#include <Audio/TankReverb.h>

#include <array>
#include <cmath>

namespace omega::volcasample
{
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
} // namespace omega::volcasample
