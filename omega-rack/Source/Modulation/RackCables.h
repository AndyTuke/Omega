#pragma once

#include <juce_graphics/juce_graphics.h>

#include <array>

namespace omega::rack
{
inline constexpr int numSlots = 8;
// A cable's slot number for the rack's own jacks (OUT 1 to OUT 8) rather than an instrument's.
inline constexpr int rackJacks = numSlots;

// A cable between two jacks in the rack, as the user made it and as it is saved: each end is a slot
// and a jack's stable id. Message thread only.
struct RackCable
{
    int fromSlot = 0;
    juce::String fromJack; // an output jack id of the instrument in fromSlot
    int toSlot = 0;        // an instrument's slot, or rackJacks
    juce::String toJack;   // an input jack id there ("out1" to "out8" on the rack's own jacks)
    juce::Colour colour;
};

// The same cable resolved to jack numbers, for the audio thread.
struct ResolvedCable
{
    int fromSlot, fromOutput, toSlot, toInput;
};

// Every resolved cable, in a fixed-size table so handing it to the audio thread allocates nothing.
// Any input takes one cable, so the table can never need more rows than there are inputs.
struct CableTable
{
    static constexpr int capacity = 512;
    std::array<ResolvedCable, capacity> rows {};
    int count = 0;
};
} // namespace omega::rack
