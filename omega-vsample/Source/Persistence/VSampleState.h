#pragma once

#include "Sequencer/VSampleMemory.h"

#include <juce_data_structures/juce_data_structures.h>

namespace omega::vsample
{
// The sequences' sounds and the songs in the saved state: whatever is not as a new instrument has it. The steps are kept by
// omega::writeDrumPatterns, and the sample, knobs and switches of the sequence on the panel by the parameters; onPanel is -1 if none is.
void writeSounds (juce::ValueTree& state, const VSampleMemory&, int onPanel);
void readSounds (const juce::ValueTree& state, VSampleMemory&); // what is not in it goes back to that
} // namespace omega::vsample
