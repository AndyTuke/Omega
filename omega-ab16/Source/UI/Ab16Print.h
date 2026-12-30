#pragma once

#include "Audio/Ab16Params.h"

#include <UI/PanelPrinter.h>

namespace omega::ab16
{
// Every place is in the pixels of the owner's picture, and the same map is in tools/panel-art/render.py.
inline constexpr omega::ui::PictureMap picture { 6.0f, 133.0f, 1456.0f / 1489.0f, 640.0f / 639.0f };

namespace place
{
inline constexpr float columns[numColumns] = { 434, 570, 706, 842, 977, 1113, 1248, 1384 };
inline constexpr float knobRows[numRows] = { 354, 556 }, keyRows[numRows] = { 441, 641 };
inline constexpr float jacks[8] = { 570, 690, 797, 884, 976, 1062, 1153, 1239 }, jackRow = 226;
inline constexpr float dialX = 187, dialY = 263, dialFrom = -105, dialStep = 30; // degrees from the top
inline constexpr float left = 122, second = 257;                                 // the columns beside the rows
inline constexpr float lampX = 71, lampY = 394, lampStep = 30.7f;
}

void printPanel (juce::Graphics&, const juce::String& title, const juce::String& line);
void drawPaleKey (juce::Graphics&, juce::Point<float> centre, juce::Colour); // the plastic of a key that is not black
} // namespace omega::ab16
