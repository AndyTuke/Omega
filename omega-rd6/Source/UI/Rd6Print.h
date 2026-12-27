#pragma once

#include <UI/StepBoxPanel.h>

namespace omega::rd6::print
{
inline const juce::Colour ink { 0xff1d1d1c }, paper { 0xffc6c6c0 }, keys { 0xffb2b2ac };

// Places on the case the small machines share (StepBoxPrinter), whose pixels these are.
inline constexpr float selectX = 428.0f, pedalX = 2078.0f;
struct Place { float numberX, nameX, y; const char* name; }; // round the INSTRUMENT knob
inline constexpr std::array<Place, 8> places {{ { 629, 592, 647, "AC" }, { 629, 592, 581, "BD" }, { 663, 627, 524, "SD" }, { 720, 685, 490, "LT" },
                                                { 787, 823, 490, "HT" }, { 846, 899, 524, "CY/CP" }, { 878, 916, 581, "OH" }, { 878, 916, 647, "CH" } }};

// Everything printed on the case but the black blocks.
void paint (juce::Graphics&, const juce::String& title, const juce::String& line, const juce::String& side);
void paintBarWord (juce::Graphics&, int key, bool chosen);
} // namespace omega::rd6::print
