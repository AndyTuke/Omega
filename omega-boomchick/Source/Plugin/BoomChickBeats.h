#pragma once

#include "Audio/BoomChickEngine.h"

#include <string_view>

namespace omega::boomchick
{
// Writes the sequence of one of our own presets, by its name, over everything there: into the sequence being played and the
// first save, a second one beside it, and a song of the two.
void playBeat (std::string_view preset, BoomChickMemory&, Tracks&);
} // namespace omega::boomchick
