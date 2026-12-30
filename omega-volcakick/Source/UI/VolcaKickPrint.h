#pragma once

#include <UI/NoteKeyEditor.h>

namespace omega::volcakick
{
// Every place is in the pixels of the owner's picture, 1600 wide, and the same map is in tools/panel-art/render.py.
inline constexpr omega::ui::PictureMap picture { 0.0f, 0.0f, 1456.0f / 1600.0f, 640.0f / 957.0f };

namespace place
{
inline constexpr float topRow = 161, colourX = 440, pulseX = 585, attackX = 730, decayX = 875;
inline constexpr float knobRow = 384, driveX = 115, toneX = 307, pitchX = 504, bendX = 709, timeX = 891, accentX = 1037, swingX = 1181, tempoX = 1326, volumeX = 1470;
inline constexpr float columns[8] = { 457, 602, 747, 891, 1036, 1181, 1326, 1471 }, buttonY = 552;
inline constexpr float keyX = 121, keyStep = 90.6f, keyY = 727, lampY = 833, socketY = 107;
// Ours, on the bare slope under the keys: the sequence's length, and which sixteen of its steps the keys are
inline const omega::ui::TouchKeyEditor::PageStrip pages { .y = 894, .lampY = 904, .ink = juce::Colour (0xffeef0f0), .keyRest = juce::Colour (0xff1c1d1f), .keyLit = juce::Colour (0xffff8080), .lamp = juce::Colour (0xffff4038), .keyHeight = 25 };
} // namespace place

inline constexpr bool isBlackKey (int key) noexcept { return ((1u << 1 | 1u << 4 | 1u << 6 | 1u << 9 | 1u << 11 | 1u << 13) >> key & 1u) != 0; } // the sharps of a keyboard from A

void printPanel (juce::Graphics&, const juce::String& title);
} // namespace omega::volcakick
