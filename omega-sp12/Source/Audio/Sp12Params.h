#pragma once

#include <Plugin/KnobSpec.h>

namespace omega::sp12
{
// The eight sliders do what the panel says at the time, and only when they move. The sounds' levels and tunings are the kit's
// own, and no parameters.
enum Knob { slider1 = 0, gain = 8, tempo, metronome, volume, numKnobs };
inline constexpr int numSliders = 8;

using omega::Display;
inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    { "slider1",   "Slider 1", 0.0f, 1.0f, 0.75f, false, Display::percent },
    { "slider2",   "Slider 2", 0.0f, 1.0f, 0.75f, false, Display::percent },
    { "slider3",   "Slider 3", 0.0f, 1.0f, 0.75f, false, Display::percent },
    { "slider4",   "Slider 4", 0.0f, 1.0f, 0.75f, false, Display::percent },
    { "slider5",   "Slider 5", 0.0f, 1.0f, 0.75f, false, Display::percent },
    { "slider6",   "Slider 6", 0.0f, 1.0f, 0.75f, false, Display::percent },
    { "slider7",   "Slider 7", 0.0f, 1.0f, 0.75f, false, Display::percent },
    { "slider8",   "Slider 8", 0.0f, 1.0f, 0.75f, false, Display::percent },
    { "gain",      "Sample Gain",      0.0f, 1.0f, 0.5f, false, Display::percent },
    { "tempo",     "Segment Tempo",    40.0f, 240.0f, 100.0f, true, Display::bpm },
    { "metronome", "Metronome Volume", 0.0f, 1.0f, 0.5f, false, Display::percent },
    { "volume",    "Mix Volume",       0.0f, 1.0f, 0.75f, false, Display::percent },
};
} // namespace omega::sp12
