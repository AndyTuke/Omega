#pragma once

#include <UI/PanelPrinter.h>

#include <array>

namespace omega::mc202::print
{
// Everything printed on the front, in the pixels of a straightened photograph of one, 1500 by 900. Over it stands a strip of
// its back with the sockets. The troughs, the keyboard and the steps in the moulding are the face's own
// (tools/panel-art/render.py, MC_X, MC_Y).
inline constexpr omega::ui::PictureMap picture { 0.0f, -46.0f / 0.66f, 1456.0f / 1500.0f, 0.66f };
inline const juce::Colour ink { 0xffeeeeea }, grey { 0xff5d5e61 }, blue { 0xff2f84c8 }, glass { 0xff8a9272 }, bar { 0xff1b2018 };

inline constexpr int socketRow = 20;                                      // in the panel's own pixels
inline constexpr float sliderRow = 253, knobRow = 485, keyRow = 623, blackRow = 743, whiteRow = 818;
inline constexpr std::array<float, 13> blackKeys { 195, 258, 319, 432, 495, 610, 673, 733, 846, 910, 1023, 1086, 1146 };
constexpr float whiteKey (int i) { return 163.8f + 59.6f * (float) i; }

void paint (juce::Graphics&, const juce::String& title, const juce::String& line);
} // namespace omega::mc202::print
