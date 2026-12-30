#pragma once

#include "Sequencer/VolcaSampleMemory.h"

#include <juce_data_structures/juce_data_structures.h>

namespace omega::volcasample
{
// The sequences' sounds and the songs in the saved state: whatever is not as a new instrument has it. The steps are kept by
// omega::writeDrumPatterns, and the sample, knobs and switches of the sequence on the panel by the parameters; onPanel is -1 if none is.
void writeSounds (juce::ValueTree& state, const VolcaSampleMemory&, int onPanel);
void readSounds (const juce::ValueTree& state, VolcaSampleMemory&); // what is not in it goes back to that
} // namespace omega::volcasample
