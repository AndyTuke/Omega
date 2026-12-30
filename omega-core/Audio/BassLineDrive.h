#pragma once

#include <Audio/BassLineParams.h>

#include <array>

namespace omega::bassline
{
// What the clock, the pattern, the keys and the sockets ask of a bass line voice in one sample.
struct Drive
{
    const std::array<float, numKnobs>& knobs;
    const std::array<int, numChoices>& choices;
    bool gate = false, struck = false; // struck: a note begins on this very sample
    bool accented = false, slides = false;
    float wantedVolts = 0.0f, bend = 0.0f;              // the pitch to go to; the bend in octaves
    float filterIn = 0.0f, filterFm = 0.0f, filterCv = 0.0f; // volts at the sockets
};

// What it gives back, for the output, the sockets and the panel.
struct Heard { float sound = 0.0f, filtered = 0.0f, pitchVolts = 0.0f, envelope = 0.0f; };
} // namespace omega::bassline
