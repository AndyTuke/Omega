#pragma once

#include <Sequencer/MotionMemory.h>
#include <Sequencer/StepNotes.h>

#include <string_view>

namespace omega::volcafm
{
// Puts what a factory preset plays in the sequences; one not known leaves them as they are.
void playLines (std::string_view preset, DrumSequencer&, StepNotes&, MotionMemory&);
}
