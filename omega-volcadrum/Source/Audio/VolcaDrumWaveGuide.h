#pragma once

#include "Audio/VolcaDrumParams.h"

#include <Audio/DcBlocker.h>
#include <Audio/Effects/ModulatedDelayLine.h>
#include <Audio/Smoother.h>

namespace omega::volcadrum
{
// The resonator all parts share: a wave that runs to and fro in a tube or along a string. A string's end sends it back as it came;
// a tube's turns it over, so the same length sounds an octave lower and hollow. Tuned low, it is an echo.
class WaveGuide
{
public:
    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate;
        line.prepare (sampleRate, 1.05 / tuneHertz (0.0f));
        dc.prepare (sampleRate);
        for (auto* s : { &turn, &feedback, &pole, &input })
            s->prepare (sampleRate, 0.008);
        length.prepare (sampleRate, 0.03);
        damped = 0.0f;
        snapNext = true;
    }

    // As often as the knobs are read.
    void set (bool isString, float decayKnob, float bodyKnob, float tuneKnob) noexcept
    {
        const double hertz = tuneHertz (tuneKnob), way = (isString ? 1.0 : 0.5) * sampleRate / hertz; // a tube sounds one wave for every two ways through it
        const double p = std::exp (-6.283185307179586 * std::min ((double) dampHertz (bodyKnob), 0.45 * sampleRate) / sampleRate);
        const double w = 6.283185307179586 * hertz / sampleRate, lag = std::atan2 (p * std::sin (w), 1.0 - p * std::cos (w)) / w;
        const double back = std::pow (10.0, -3.0 * (way / sampleRate) / ringSeconds (decayKnob));
        give (turn, isString ? 1.0f : -1.0f);
        give (feedback, (float) std::min (0.9995, back));
        give (pole, (float) p);
        give (input, (float) std::sqrt (1.0 - back * back)); // rings as loud however long it does
        give (length, (float) std::max (2.0, way - lag));
        snapNext = false;
    }

    float next (float in) noexcept
    {
        const float p = pole.next(), echo = line.read (length.next());
        damped = echo + p * (damped - echo);
        const float back = dc.process (turn.next() * feedback.next() * damped);
        line.push (std::tanh (0.25f * (in * input.next() + back)) * 4.0f);
        return echo;
    }

private:
    void give (Smoother& s, float v) noexcept { snapNext ? s.snapTo (v) : s.setTarget (v); }

    ModulatedDelayLine line;
    DcBlocker dc;
    Smoother turn, feedback, pole, input, length;
    double sampleRate = 96000.0;
    float damped = 0.0f;
    bool snapNext = true;
};
} // namespace omega::volcadrum
