#pragma once

#include <Sequencer/DrumSequencer.h>

#include <juce_data_structures/juce_data_structures.h>

namespace omega
{
// A drum machine's patterns in its saved state: every pattern that is not empty, with its length, its scale, its accents and
// a row of steps for each voice, in hexadecimal.
void writeDrumPatterns (juce::ValueTree& state, const DrumSequencer&, int numVoices);

// Takes the patterns from a saved state; one not in it becomes empty. A state with no patterns at all changes nothing.
void readDrumPatterns (const juce::ValueTree& state, DrumSequencer&, int numVoices);
} // namespace omega
