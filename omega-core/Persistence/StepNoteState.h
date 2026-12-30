#pragma once

#include <Sequencer/StepNotes.h>

#include <juce_data_structures/juce_data_structures.h>

namespace omega
{
// Recorded notes in a saved state: a node for each pattern and line that has any, eight digits for every note of every step.
void writeStepNotes (juce::ValueTree& state, const StepNotes&);
void readStepNotes (const juce::ValueTree& state, StepNotes&); // a pattern that is not in it has none
} // namespace omega
