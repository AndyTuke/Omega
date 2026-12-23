#pragma once

#include <juce_graphics/juce_graphics.h>

#include <array>

namespace omega { class PatchBay; }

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
    juce::Colour colour;   // fully transparent: the default colour

    // Only drawing (docs/design-ui-family.md, "Patch cables"): the input this cable's far end is
    // stacked on (an empty stackJack for none), and its place among the plugs of a stack.
    int stackSlot = -1;
    juce::String stackJack;
    int order = 0;
};

// A cable inside one slot (kept in that instrument's own parameters) whose far end is stacked on an
// input in another slot. The instrument's state never names a jack outside itself, so the rack keeps
// the link (docs/design-plugin-family.md, "Cable layer").
struct RackStackLink
{
    int toSlot = 0;
    juce::String toJack;
    int onSlot = 0;
    juce::String onJack;
};

// The same cable resolved to jack numbers, for the audio thread. The bays are filled in when the
// snapshot is published; a snapshot's instruments outlive it, so the pointers stay valid.
struct ResolvedCable
{
    int fromSlot, fromOutput, toSlot, toInput;
    omega::PatchBay* fromBay = nullptr;
    omega::PatchBay* toBay = nullptr;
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
