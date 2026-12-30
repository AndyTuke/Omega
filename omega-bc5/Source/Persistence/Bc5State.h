#pragma once

#include "Sequencer/Bc5Memory.h"

#include <juce_data_structures/juce_data_structures.h>

namespace omega::bc5
{
// The songs, what ROLL and CHANCE do, and the MIDI channels, in the plugin's saved state.
void writeMemory (juce::ValueTree& state, const Bc5Memory&);
void readMemory (const juce::ValueTree& state, Bc5Memory&); // a state without them leaves them as new
} // namespace omega::bc5
