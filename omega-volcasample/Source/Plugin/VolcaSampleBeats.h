#pragma once

#include "Sequencer/VolcaSampleMemory.h"

#include <Sequencer/DrumSequencer.h>

#include <string_view>

namespace omega::volcasample
{
// Writes the sequences, their sounds and the song of one of our own presets, by its name, over what is there.
void playBeat (std::string_view preset, VolcaSampleMemory&, DrumSequencer&);
} // namespace omega::volcasample
