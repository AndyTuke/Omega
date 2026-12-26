#pragma once

#include <Plugin/KnobSpec.h>

namespace omega::minipops7
{
enum Knob
{
    quijadaPitch, quijadaLevel, guiroPitch, guiroLevel, tambourineLevel, balance,
    distortion, tone, distortionLevel, tempo, volume,
    numKnobs
};

using omega::Display;

inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    { "quijadaPitch",    "Quijada Pitch",     0.0f,    1.0f,     0.5f,   false, Display::percent },
    { "quijadaLevel",    "Quijada Level",     0.0f,    1.0f,     0.6f,   false, Display::percent },
    { "guiroPitch",      "Guiro Pitch",       0.0f,    1.0f,     0.5f,   false, Display::percent },
    { "guiroLevel",      "Guiro Level",       0.0f,    1.0f,     0.6f,   false, Display::percent },
    { "tambourineLevel", "Tambourine Level",  0.0f,    1.0f,     0.6f,   false, Display::percent },
    { "balance",         "Balance",           0.0f,    1.0f,     0.5f,   false, Display::percent }, // 0 bass drum, 1 cymbals and hi-hat
    { "distortion",      "Distortion",        0.0f,    1.0f,     0.4f,   false, Display::percent },
    { "tone",            "Distortion Tone",   475.0f,  20000.0f, 6000.0f, true, Display::hertz },
    { "distortionLevel", "Distortion Level",  0.0f,    1.0f,     0.5f,   false, Display::percent },
    { "tempo",           "Tempo",             40.0f,   300.0f,   120.0f, true,  Display::bpm },
    { "volume",          "Volume",            0.0f,    1.0f,     0.7f,   false, Display::percent },
};
} // namespace omega::minipops7
