#pragma once

#include <UI/TouchKeyEditor.h>

namespace omega::volcabeats
{
// Every place is in the pixels of the owner's picture, 1600 wide, and the same map is in tools/panel-art/render.py.
inline constexpr omega::ui::PictureMap picture { 0.0f, 0.0f, 1456.0f / 1600.0f, 640.0f / 956.0f };

namespace place
{
inline constexpr float columns[4] = { 455, 601, 746, 891 }, rows[3] = { 300, 413, 525 };      // the drums' knobs
inline constexpr float right[4] = { 1036, 1181, 1326, 1471 }, buttonRows[2] = { 435, 536 };   // the knobs and buttons beside them
inline constexpr float stutter[2] = { 117, 307 }, stutterY = 382;
inline constexpr float keyX = 122, keyStep = 90.33f, keyY = 737, lampY = 866, socketY = 105;
// Ours, on the bare strip under the keys: the sequence's length, and which sixteen of its steps the keys are
inline const omega::ui::TouchKeyEditor::PageStrip pages { .y = 907, .lampY = 917, .ink = juce::Colour (0xffb59c62), .keyRest = juce::Colour (0xffcdd5de), .keyLit = juce::Colour (0xffffe08a), .lamp = juce::Colour (0xffffa41c) };
}

void printPanel (juce::Graphics&, const juce::String& title);
} // namespace omega::volcabeats
