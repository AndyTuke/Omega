#pragma once

#include "Sequencer/Qg8Project.h"

#include <juce_data_structures/juce_data_structures.h>

namespace omega::qg8
{
// The project in the saved state: every pattern being played and every saved one that is there, only the lines in use and
// the steps that hold something, and what the sockets carry. Both take the project's lock.
void writeProject (juce::ValueTree& state, const Project&);
// Reads and checks all of it before anything is swapped. A state that holds no project changes nothing.
bool readProject (const juce::ValueTree& state, Project&);
} // namespace omega::qg8
