#pragma once

#include <UI/NoteKeyEditor.h>

namespace omega::volcabass
{
// Every place is in the pixels of the owner's picture, 1600 wide, and the same map is in tools/panel-art/render.py.
inline constexpr omega::ui::PictureMap picture { 0.0f, 0.0f, 1456.0f / 1600.0f, 640.0f / 952.0f };

namespace place
{
inline constexpr float top[4] = { 440, 585, 730, 874 }, topY = 157;                                // TEMPO and the envelope
inline constexpr float octaveX = 117, peakX = 307, cutoffX = 507, rateX = 710, intX = 890, volumeX = 1471, knobY = 381;
inline constexpr float columns[8] = { 456, 601, 746, 891, 1036, 1181, 1326, 1471 }, buttonY = 547; // the buttons; the PITCH knobs stand over 5 to 7
inline constexpr float keyX = 122, keyStep = 90.4f, keyY = 737, lampY = 866, socketY = 105;
// Ours, on the bare strip under the keys: the sequence's length, and which sixteen of its steps the keys are
inline const omega::ui::TouchKeyEditor::PageStrip pages { .y = 907, .lampY = 917, .ink = juce::Colour (0xffb59c62), .keyRest = juce::Colour (0xffdfe2e6), .keyLit = juce::Colour (0xffffb4aa), .lamp = juce::Colour (0xffff4a40) };
}

void printPanel (juce::Graphics&, const juce::String& title);
} // namespace omega::volcabass
