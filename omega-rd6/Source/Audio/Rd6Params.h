#pragma once

#include <Plugin/KnobSpec.h>

namespace omega::rd6
{
enum Knob
{
    accent, bassLevel, snareLevel, tomLevel, cymbalLevel, hatLevel,
    distortion, tone, distortionLevel, tempo, volume,
    numKnobs
};

using omega::Display;

inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    { "accent",          "Accent",           0.0f,   1.0f,    0.5f,    false, Display::percent },
    { "bassLevel",       "Bass Drum",        0.0f,   1.0f,    0.5f,    false, Display::percent },
    { "snareLevel",      "Snare Drum",       0.0f,   1.0f,    0.5f,    false, Display::percent },
    { "tomLevel",        "Low and High Tom", 0.0f,   1.0f,    0.5f,    false, Display::percent },
    { "cymbalLevel",     "Cymbal and Clap",  0.0f,   1.0f,    0.5f,    false, Display::percent },
    { "hatLevel",        "Hi-Hat",           0.0f,   1.0f,    0.5f,    false, Display::percent },
    { "distortion",      "Distortion",       0.0f,   1.0f,    0.35f,   false, Display::percent },
    { "tone",            "Tone",             500.0f, 8000.0f, 3000.0f, true,  Display::hertz },
    { "distortionLevel", "Distortion Level", 0.0f,   1.0f,    0.5f,    false, Display::percent },
    { "tempo",           "Tempo",            40.0f,  300.0f,  120.0f,  true,  Display::bpm },
    { "volume",          "Volume",           0.0f,   1.0f,    0.7f,    false, Display::percent },
};
} // namespace omega::rd6
