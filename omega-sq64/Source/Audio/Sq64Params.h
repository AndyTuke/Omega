#pragma once

#include "Sequencer/Sq64Pattern.h"

#include <Plugin/KnobSpec.h>

namespace omega::sq64
{
// The few settings a host can automate; the patterns and the rest are in Project.
enum Param { tempo, swing, numParams };
inline constexpr omega::KnobSpec knobSpecs[numParams] =
{
    { "tempo", "Tempo", 30.0f, 300.0f, 120.0f, false, omega::Display::bpm },
    { "swing", "Swing", 0.25f, 0.75f, 0.5f, false, omega::Display::percent },
};
namespace ids
{
inline constexpr const char* syncSource = "syncSource";
inline constexpr const char* mutes[numLines] = { "muteA", "muteB", "muteC", "muteD1", "muteD2", "muteD3", "muteD4", "muteD5", "muteD6", "muteD7", "muteD8",
                                                 "muteD9", "muteD10", "muteD11", "muteD12", "muteD13", "muteD14", "muteD15", "muteD16" };
}
} // namespace omega::sq64
