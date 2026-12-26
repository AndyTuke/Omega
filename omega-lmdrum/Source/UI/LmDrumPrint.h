#pragma once

#include <UI/PanelPrinter.h>

namespace omega::lmdrum::print
{
// The panel's places are measured on the owner's picture of the original, 2000 pixels wide.
// tools/panel-art/render.py (LM_X, LM_Y) cuts the sliders' slots by the same measure.
inline constexpr omega::ui::PictureMap picture { 37.0f, 62.0f, 1456.0f / 1926.0f, 0.635f };
inline juce::Point<int> spot (float px, float py) { return picture.spot (px, py); }

inline const juce::Colour orange { 0xfff0764f }, panel { 0xff232324 };

constexpr float sliderX (int slider) { return 1075.0f + 55.67f * (float) slider; }
constexpr float padX (int pad) { return 128.0f + 116.6f * (float) (pad % 8); }
constexpr float padY (int pad) { return pad < 8 ? 807.0f : 940.0f; }
inline constexpr float panRow = 565.0f, voiceRow = 681.0f, levelRow = 891.0f;

// Everything printed on the panel. title: the name, solid up to its second capital and outlined from there on.
void paint (juce::Graphics&, const juce::String& title, const juce::String& subtitle);
} // namespace omega::lmdrum::print
