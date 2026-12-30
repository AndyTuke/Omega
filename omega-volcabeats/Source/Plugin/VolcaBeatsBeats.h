#pragma once

#include <Sequencer/DrumSequencer.h>
#include <Sequencer/MotionMemory.h>

#include <string_view>

namespace omega::volcabeats
{
// Writes the sequences of one of our own presets, by its name, over what is there.
void playBeat (std::string_view preset, DrumSequencer&, MotionMemory&);
} // namespace omega::volcabeats
