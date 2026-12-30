#pragma once

#include <UI/TouchKeyEditor.h>

namespace omega::volcasample
{
// Every place is in the pixels of the owner's picture, 1600 wide, and the same map is in tools/panel-art/render.py.
inline constexpr omega::ui::PictureMap picture { 0.0f, 122.0f, 1456.0f / 1600.0f, 640.0f / 955.0f };

namespace place
{
inline constexpr float columns[4] = { 455, 600, 745, 891 }, rows[3] = { 419, 533, 644 }; // the grey field's knobs
inline constexpr float right[4] = { 1036, 1181, 1326, 1471 };                             // the knobs and buttons beside it
inline constexpr float buttonRows[2] = { 555, 654 }, isolator[2] = { 114, 306 }, isolatorY = 503;
inline constexpr float keyX = 120, keyStep = 90.5f, keyY = 847, lampY = 964, socketY = 224;
// Ours, on the bare strip under the keys: the sequence's length, and which sixteen of its steps the keys are
inline const omega::ui::TouchKeyEditor::PageStrip pages { .y = 1019, .lampY = 1029, .ink = juce::Colour (0xff77777a), .keyRest = juce::Colour (0xfff0f0ee), .keyLit = juce::Colour (0xffffb4aa), .lamp = juce::Colour (0xffff3228) };
}

void printPanel (juce::Graphics&, const juce::String& title);
} // namespace omega::volcasample
