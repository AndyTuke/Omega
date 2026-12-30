#pragma once

#include "Audio/Sq64Engine.h"
#include "UI/Sq64Surface.h"

#include <UI/PanelPrinter.h>

namespace omega::sq64
{
// The original's front fills the lower part of the panel; above it is its back edge, where its sockets are, each behind its
// own mark on the front.
inline constexpr omega::ui::PictureMap picture { 34.0f, 101.5f, 1.2873f, 1.2873f };

namespace place // in the picture's pixels, but for the sizes of what is on the panel
{
inline constexpr float jackRow = 157.0f, barTop = 211.5f, barBottom = 237.0f;
inline constexpr float midiJacks[3] = { 306.6f, 343.2f, 379.9f }, syncJacks[2] = { 416.5f, 453.0f };
inline constexpr float glassRow = 300.0f, knobs[numKnobs] = { 159.0f, 254.0f, 791.0f, 917.5f, 1013.0f, 1109.0f };
inline constexpr float keyRow = 364.0f, firstColumn = 161.0f, columnStep = 63.1f, tracksX = 91.5f, firstRow = 412.0f, rowStep = 46.6f, legendRow = 579.0f;
inline constexpr int knobSize = 62;
constexpr float column (int c) { return firstColumn + columnStep * (float) c; }
constexpr float row (int r) { return firstRow + rowStep * (float) r; }
constexpr float socket (int output) { return output < outTrig ? 489.0f + 36.55f * (float) output : 818.3f + 36.7f * (float) (output - outTrig); } // MOD to the last trigger
struct KeySpot { float x, y, width, height; }; // the middle in the picture, the size on the panel
KeySpot of (Key);
inline constexpr float padWidth = 65.0f, padHeight = 42.5f;
} // namespace place

void printPanel (juce::Graphics&, const juce::String& title, const juce::String& line);
void drawKey (juce::Graphics&, juce::Rectangle<float> face, Key, juce::Colour light); // what is printed on it, lit from below
void drawPad (juce::Graphics&, juce::Rectangle<float> face, juce::Colour light);      // a thin bar of light near its top edge
} // namespace omega::sq64
