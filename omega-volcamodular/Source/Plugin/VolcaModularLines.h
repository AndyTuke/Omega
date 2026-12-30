#pragma once

#include <Sequencer/MotionMemory.h>
#include <Sequencer/StepNotes.h>

#include <string_view>

namespace omega::volcamodular
{
// Writes the sequences of one of our own presets, by its name, over what is there.
void playLines (std::string_view preset, DrumSequencer&, StepNotes&, MotionMemory&);
} // namespace omega::volcamodular
