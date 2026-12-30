#pragma once

#include <UI/TouchKeyEditor.h>

namespace omega::volcadrum
{
// Every place is in the pixels of the owner's picture, 1600 wide, and the same map is in tools/panel-art/render.py.
inline constexpr omega::ui::PictureMap picture { 0.0f, 0.0f, 1456.0f / 1600.0f, 640.0f / 953.0f };

namespace place
{
inline constexpr float columns[4] = { 205, 350, 495, 641 }, upperRow = 294, lowerRow = 419; // the parts' knobs
inline constexpr float decayX = 893, bodyX = 1039, tuneX = 965, globalX[3] = { 1221, 1350, 1478 }, globalY = 237;
inline constexpr float leftButtons[3] = { 350, 495, 641 }, rightButtons[5] = { 893, 1039, 1184, 1329, 1475 }, buttonY = 543;
inline constexpr float keyX = 121, keyStep = 90.7f, keyY = 735, lampY = 868, socketY = 103;
inline constexpr float screenLeft = 473, screenTop = 51, screenRight = 776, screenBottom = 177;
// Ours, at the foot of the slope: the sequence's length, and which sixteen of its steps the keys are
inline const omega::ui::TouchKeyEditor::PageStrip pages { .y = 911, .lampY = 919, .ink = juce::Colour (0xffcfc3a8), .keyRest = juce::Colour (0xff151515), .keyLit = juce::Colour (0xffff8a80), .lamp = juce::Colour (0xffff4038), .keyHeight = 22 };
} // namespace place

inline constexpr bool isBlackKey (int key) noexcept { return key % 4 == 0; }

void printPanel (juce::Graphics&, const juce::String& title);
} // namespace omega::volcadrum
