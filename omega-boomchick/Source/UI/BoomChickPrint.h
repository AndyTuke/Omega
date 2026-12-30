#pragma once

#include <UI/PanelPrinter.h>

namespace omega::boomchick
{
// Every place is in the pixels of the owner's picture, and the same map is in tools/panel-art/render.py.
inline constexpr omega::ui::PictureMap picture { 40.0f, 45.0f, 1456.0f / 1695.0f, 640.0f / 1085.0f };

namespace place
{
inline constexpr float columns[7] = { 135, 282, 432, 582, 732, 882, 1034 }, rows[4] = { 180, 332, 485, 635 }; // the drums' knobs
inline constexpr float right = 1184, valueY = 562;                                                          // the knobs beside them
inline constexpr float lampX[2] = { 418, 718 }, lampY[4] = { 291, 326, 362, 398 };                          // what bends each drum: noise, square, saw, triangle
inline constexpr float jacks[4] = { 1337, 1435, 1532, 1631 }, jackRows[5] = { 228, 334, 441, 547, 654 };
inline constexpr float pageX[4] = { 1510, 1555, 1600, 1645 }, pageY = 656;
inline constexpr float keyX = 147, keyStep = 98.7f, keyRows[2] = { 822, 964 };
}

void printPanel (juce::Graphics&, const juce::String& title);
// What is printed on the upper keys, in the middle of each; bright: the key is lit.
void drawKeySign (juce::Graphics&, juce::Point<float> centre, int upperKey, bool bright);
void drawStepNumber (juce::Graphics&, juce::Point<float> centre, int step);
} // namespace omega::boomchick
