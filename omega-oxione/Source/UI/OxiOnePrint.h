#pragma once

#include "UI/OxiOneSurface.h"

#include <UI/PanelPrinter.h>

namespace omega::oxione
{
// The original's front fills the lower part of the panel; above it is its back edge, where its sockets are.
inline constexpr omega::ui::PictureMap picture { 237.0f, 328.6f, 0.8166f, 0.8166f };

namespace place
{
inline constexpr int gridLeft = 527, gridTop = 155, gridWidth = 939, gridHeight = 466;
inline constexpr float padSize = 41.0f;
inline constexpr float knobs[4] = { 297, 432, 570, 707 }, knobRow = 685;
inline constexpr int knobSize = 58;
inline constexpr float jackRow = 74.0f; // from here on in the panel's own pixels
inline constexpr float clockJacks[2] = { 72, 134 }, cvInJacks[2] = { 218, 280 };
inline constexpr float cvJack = 370, gateJack = 926, jackStep = 68;
struct KeySpot { float x, y, width, height; bool hasFrame; }; // the middle in the picture, the size on the panel
KeySpot of (Key);
} // namespace place

void printPanel (juce::Graphics&, const juce::String& title);
// What is on a key: its own sign, and in the second colour the one it has with SHIFT.
void drawSigns (juce::Graphics&, juce::Rectangle<float> face, Key, juce::Colour sign, juce::Colour second);
} // namespace omega::oxione
