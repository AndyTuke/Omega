#pragma once

#include "Sequencer/OxiOneProject.h"

#include <juce_data_structures/juce_data_structures.h>

namespace omega::oxione
{
// The project in the saved state, in two parts: what is being played, and the shelf, which holds the saved patterns, the
// songs, the chords and what the sockets carry. A factory sound leaves the shelf alone. Both functions take the lock.
inline constexpr const char* shelfName = "SHELF";
void writeProject (juce::ValueTree& state, const Project&);
// Reads and checks all of a part before anything is swapped. A part that the state does not hold stays as it is.
bool readProject (const juce::ValueTree& state, Project&);
} // namespace omega::oxione
