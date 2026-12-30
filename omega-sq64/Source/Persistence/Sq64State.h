#pragma once

#include "Sequencer/Sq64Project.h"

#include <juce_data_structures/juce_data_structures.h>

#include <memory>

namespace omega::sq64
{
inline const juce::Identifier projectTree { "PROJECT" }, deviceTree { "PROJECTS" };

// A project with only the patterns that hold something. Reading checks every number; nothing is out of range afterwards.
juce::ValueTree treeOf (const Content&);
std::unique_ptr<Content> contentFrom (const juce::ValueTree&);
std::uint64_t nameIn (const juce::ValueTree& project); // without reading the rest
// GLOBAL, and what the panel has been set to.
void writeGlobals (juce::ValueTree&, const Project&);
void readGlobals (const juce::ValueTree&, Project&);
} // namespace omega::sq64
