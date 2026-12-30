#pragma once

#include <Plugin/KnobSpec.h>

namespace omega::oxione
{
// The few settings a host can automate; patterns and the rest are in Project.
enum Knob { tempo, numKnobs };
inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    { "tempo", "Tempo", 20.0f, 300.0f, 120.0f, false, omega::Display::bpm },
};
} // namespace omega::oxione
