#pragma once

#include <UI/NoteKeyEditor.h>

namespace omega::volcakeys
{
// Every place is in the pixels of the owner's picture, 1600 wide, and the same map is in tools/panel-art/render.py.
inline constexpr omega::ui::PictureMap picture { 0.0f, 0.0f, 1456.0f / 1600.0f, 640.0f / 953.0f };

namespace place
{
inline constexpr float columns[4] = { 356, 513, 670, 827 }, rows[3] = { 195, 306, 418 }; // the twelve small knobs
inline constexpr float chooserX = 184, voiceY = 249, octaveY = 443;
inline constexpr float right[4] = { 1035, 1180, 1324, 1468 }, rightY = 295, buttonY = 443; // the delay's knobs, TEMPO and VOLUME, and the buttons under them
inline constexpr float keyX = 123, keyStep = 90.4f, keyY = 752, lampY = 867, sharpY = 619, socketY = 104;
// The keys are F to G two octaves up: after which of the sixteen naturals there is a sharp, and where
inline constexpr int numSharps = 11, afterNatural[numSharps] = { 0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14 };
constexpr float sharpX (int s) { return keyX + keyStep * ((float) afterNatural[s] + 0.5f); }
// Ours, on the bare strip under the keys: the sequence's length, and which sixteen of its steps the keys are
inline const omega::ui::TouchKeyEditor::PageStrip pages { .y = 907, .lampY = 917, .ink = juce::Colour (0xffc4a36a), .keyRest = juce::Colour (0xffb0935e), .keyLit = juce::Colour (0xffffb4aa), .lamp = juce::Colour (0xffff4a50), .keyHeight = 24 };
}

void printPanel (juce::Graphics&, const juce::String& title);
} // namespace omega::volcakeys
