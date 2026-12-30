#pragma once

#include "Sequencer/BoomChickMemory.h"

#include <juce_data_structures/juce_data_structures.h>

namespace omega::boomchick
{
// The songs, what ROLL and CHANCE do, and the MIDI channels, in the plugin's saved state.
void writeMemory (juce::ValueTree& state, const BoomChickMemory&);
void readMemory (const juce::ValueTree& state, BoomChickMemory&); // a state without them leaves them as new
} // namespace omega::boomchick
