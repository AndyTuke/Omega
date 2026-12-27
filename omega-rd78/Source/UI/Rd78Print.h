#pragma once

#include <UI/PanelPrinter.h>

namespace omega::rd78::print
{
// The panel's places are measured on the owner's picture of the original, 2000 pixels wide, its case from 3 to 1997 across
// and 38 to 1090 down. tools/panel-art/render.py (RD_X, RD_Y) places the case's slots the same way.
inline constexpr omega::ui::PictureMap picture { 3.0f, 38.0f, 1456.0f / 1994.0f, 640.0f / 1052.0f };
inline juce::Point<int> spot (float px, float py) { return picture.spot (px, py); }

inline const juce::Colour ink { 0xffa6a8a9 }, paper { 0xff242628 }, red { 0xffe2502f };

inline constexpr float knobRow = 261.0f, middleRow = 467.0f, lampRow = 787.0f, keyRow = 870.0f;
inline constexpr float knobs[12] = { 121, 282, 441, 601, 761, 920, 1080, 1239, 1398, 1558, 1717, 1877 };
inline constexpr float tempoX = 124, measureX = 361, instrumentX = 599, modeX = 965, variationX = 1239, volumeX = 1875;
inline constexpr float instrumentSwitchX = 816, instrumentSwitchRows[4] = { 368, 435, 502, 569 };
inline constexpr float firstKey = 369.0f, keyPitch = 90.1f, functionX = 279.0f;
constexpr float keyX (int key) { return firstKey + keyPitch * (float) key; }

// Everything printed on the case. title, line and side: the name and the two lines beside it; the name is pressed into the
// front edge too.
void paint (juce::Graphics&, const juce::String& title, const juce::String& line, const juce::String& side);
// The grey boxes under the step numbers; chosen: the bar of a long pattern the keys show.
void paintBarWord (juce::Graphics&, int key, bool chosen);
juce::Rectangle<float> barBox (int key);
} // namespace omega::rd78::print
