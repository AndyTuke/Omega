#pragma once

#include "Sequencer/VSampleMemory.h"

#include <Sequencer/DrumSequencer.h>

#include <string_view>

namespace omega::vsample
{
// Writes the sequences, their sounds and the song of one of our own presets, by its name, over what is there.
void playBeat (std::string_view preset, VSampleMemory&, DrumSequencer&);
} // namespace omega::vsample
