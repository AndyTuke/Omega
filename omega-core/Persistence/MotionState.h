#pragma once

#include <Sequencer/MotionMemory.h>

#include <juce_data_structures/juce_data_structures.h>

namespace omega
{
// Recorded knob movements in a saved state: a node for each pattern and voice that has any, with a property for each lane.
void writeMotion (juce::ValueTree& state, const MotionMemory&, const juce::StringArray& laneNames);
void readMotion (const juce::ValueTree& state, MotionMemory&, const juce::StringArray& laneNames);

juce::String motionText (const MotionRow&);
MotionRow motionFrom (const juce::String&); // a shorter row, from when patterns had fewer steps, is the start of one
} // namespace omega
