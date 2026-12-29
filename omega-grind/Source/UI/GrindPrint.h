#pragma once

#include <UI/PanelPrinter.h>

namespace omega::grind
{
// Every place is in the pixels of the owner's picture, 2000 wide, and the same map is in tools/panel-art/render.py.
inline constexpr omega::ui::PictureMap picture { 50.0f, 66.0f, 1456.0f / 1900.0f, 640.0f / 944.0f };

namespace place
{
inline constexpr float socketX = 437.0f, socketStep = 87.2f, socketY[2] = { 140.0f, 226.0f };
inline constexpr float columns[8] = { 190, 420, 650, 880, 1118, 1349, 1580, 1810 };
inline constexpr float topRow = 383, lowRow = 643, smallRow = 491, switchRow = 511, shapeRow = 645;
inline constexpr float modelLampX = 429, modelLampStep = 23.8f, keyRowTop = 806, keyRowLow = 902;
inline constexpr float smallKeys[4] = { 377, 464, 551, 639 }, locationX = 754, locationStep = 31.7f;
inline constexpr float upperKeys[5] = { 1135, 1222, 1397, 1484, 1571 }, upperY = 793, lowerX = 1091, lowerY = 911;
inline constexpr float songY = 988, tempoX = 330, assignX = 720, syncX = 1100, stepsX = 1500, slidePitch = 14; // ours, on the case's edge
}

void printPanel (juce::Graphics&, const juce::String& title);
} // namespace omega::grind
