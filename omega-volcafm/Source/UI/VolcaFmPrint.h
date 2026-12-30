#pragma once

#include <UI/NoteKeyEditor.h>

namespace omega::volcafm
{
// Every place is in the pixels of the owner's picture, 1600 wide, and the same map is in tools/panel-art/render.py.
inline constexpr omega::ui::PictureMap picture { 0.0f, 0.0f, 1456.0f / 1600.0f, 640.0f / 953.0f };

namespace place
{
inline constexpr float columns[4] = { 393, 538, 684, 829 }, rows[2] = { 222, 334 }; // the small knobs: modulator, carrier, LFO, and PROGRAM over ALGRTM
inline constexpr float sliders[2] = { 160, 240 }, sliderY = 337, sliderTravel = 212;
inline constexpr float right[4] = { 1036, 1182, 1327, 1473 }, rightY = 297, buttonY = 445; // the arpeggiator's knobs, TEMPO and VOLUME, and the buttons under them
inline constexpr float keyX = 121, keyStep = 90.6f, keyY = 755, lampY = 870, sharpY = 621, socketY = 105;
// The keys are F to G two octaves up: after which of the sixteen naturals there is a sharp, and where
inline constexpr int numSharps = 11, afterNatural[numSharps] = { 0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14 };
constexpr float sharpX (int s) { return keyX + keyStep * ((float) afterNatural[s] + 0.5f); }
// Ours, on the bare strip under the keys: the sequence's length, and which sixteen of its steps the keys are
inline const omega::ui::TouchKeyEditor::PageStrip pages { .y = 909, .lampY = 919, .ink = juce::Colour (0xffd9b792), .keyRest = juce::Colour (0xffc7a37c), .keyLit = juce::Colour (0xffa8fff2), .lamp = juce::Colour (0xff6ff0ff), .keyHeight = 24 };
}

void printPanel (juce::Graphics&, const juce::String& title);
} // namespace omega::volcafm
