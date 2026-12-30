#pragma once

#include <UI/PanelPrinter.h>

#include <array>

namespace omega::tb303::print
{
// Everything printed on the front, measured on a photograph of one 1656 pixels wide, its case from 20 to 800 down. Over it
// stands a strip of the case's back. The black blocks and the wear are the face's own (tools/panel-art/render.py, TB_X, TB_Y).
inline constexpr omega::ui::PictureMap picture { 15.0f, 20.0f - 66.0f * 780.0f / 574.0f, 1456.0f / 1625.0f, 574.0f / 780.0f };
inline const juce::Colour ink { 0xff24221f }, paper { 0xffd9d6cc }, orange { 0xffe2562a };

inline constexpr int backRow = 31; // the sockets' height, in the panel's own pixels
inline constexpr float smallRow = 103.0f, bigRow = 298.0f, blackLamp = 462.0f, blackRow = 517.0f, whiteLamp = 567.0f, whiteRow = 621.0f, broadRow = 512.0f;
inline constexpr std::array<float, 6> smallKnobs { 495, 617, 738, 859, 980, 1102 };
inline constexpr float tempoAt = 250.0f, groupAt = 494.0f, modeAt = 738.0f, volumeAt = 1436.0f, runAt = 124.0f, tapAt = 1526.0f;
inline constexpr std::array<float, 13> keyboard { 414, 458, 502, 547, 590, 680, 725, 769, 814, 858, 903, 947, 1036 }; // C to C
inline constexpr std::array<float, 4> timeKeys { 1131, 1219, 1309, 1398 }; // DOWN, UP, ACCENT, SLIDE
constexpr bool isBlack (int key) { return key == 1 || key == 3 || key == 6 || key == 8 || key == 10; }
struct Tag { float x, y; const char* name; };
inline constexpr std::array<Tag, 7> groups { { { 406, 316, "1" }, { 407, 281, "2" }, { 424, 246, "3" }, { 459, 220, "4" }, { 532, 220, "5" }, { 564, 246, "6" }, { 581, 281, "7" } } };

void paint (juce::Graphics&, const juce::String& title, const juce::String& line, const juce::String& side);

// The stickers somebody put on it years ago. The pictures are on the owner's PC only, so a null one is simply not there.
void stickers (juce::Graphics&, const juce::Image& round, const juce::Image& wide, const juce::Image& torn, const juce::Image& black);
} // namespace omega::tb303::print
