#pragma once

#include <UI/PanelPrinter.h>

namespace omega::rd8::print
{
// The panel's places are measured on the owner's picture of the original, 2000 pixels wide.
// tools/panel-art/render.py (rd8_face) makes the blocks and the switches' slots by the same measure.
inline constexpr omega::ui::PictureMap picture { 40.0f, 50.0f, 1456.0f / 1920.0f, 640.0f / 990.0f };
inline juce::Point<int> spot (float px, float py) { return picture.spot (px, py); }

inline const juce::Colour ink { 0xff9297ab }, dark { 0xff14151a }, orange { 0xfff36a1e }, cream { 0xfffdfad6 };

constexpr float stripX (int strip) { return 529.0f + 118.0f * (float) strip; }
constexpr float stepX (int step) { return 492.0f + 82.0f * (float) step; }
inline constexpr float levelRow = 280.0f, middleRow = 408.0f, lowRow = 537.0f, switchRow = 581.0f, nameRow = 632.0f, selectRow = 679.0f, stepRow = 905.0f;

// Everything printed on the panel.
void paint (juce::Graphics&, const juce::String& title, const juce::String& line, const juce::String& side);
} // namespace omega::rd8::print
