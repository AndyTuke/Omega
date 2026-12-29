#pragma once

#include "Sequencer/VSampleMemory.h"

#include <juce_data_structures/juce_data_structures.h>

namespace omega::vsample
{
// The sequences' sounds and the songs in the saved state: whatever is not as a new instrument has it. The steps are kept by
// omega::writeDrumPatterns.
void writeSounds (juce::ValueTree& state, const VSampleMemory&);
void readSounds (const juce::ValueTree& state, VSampleMemory&); // what is not in it goes back to that
} // namespace omega::vsample
