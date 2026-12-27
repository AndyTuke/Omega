#pragma once

#include <UI/PanelPrinter.h>

#include <array>

namespace omega::bmx::print
{
// The panel's places are measured on the owner's picture of the original, 2000 pixels wide.
// tools/panel-art/render.py (bmx_face) cuts the faders' slots by the same measure.
inline constexpr omega::ui::PictureMap picture { 37.0f, 62.0f, 1456.0f / 1926.0f, 0.635f };
inline juce::Point<int> spot (float px, float py) { return picture.spot (px, py); }

inline const juce::Colour white { 0xffeef0f2 }, blue { 0xff3d93c4 }, panel { 0xff232324 };

inline constexpr std::array<float, 3> padRows { 710.0f, 840.0f, 970.0f };
constexpr float columnX (int column) { return 127.0f + 116.7f * (float) column; }     // the left half: a column to a card
constexpr float keyColumnX (int column) { return 1111.0f + 108.6f * (float) column; } // the right half's keys
inline constexpr float panRow = 210.0f, faderRow = 370.0f, assignRow = 535.0f, assignKeyRow = 610.0f;

// Everything printed on the panel. title: the name, in outlined letters.
void paint (juce::Graphics&, const juce::String& title, const juce::String& subtitle);
} // namespace omega::bmx::print
