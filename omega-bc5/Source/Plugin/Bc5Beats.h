#pragma once

#include "Audio/Bc5Engine.h"

#include <string_view>

namespace omega::bc5
{
// Writes the sequence of one of our own presets, by its name, over everything there: into the sequence being played and the
// first save, a second one beside it, and a song of the two.
void playBeat (std::string_view preset, Bc5Memory&, Tracks&);
} // namespace omega::bc5
