#pragma once

#include <UI/PanelPrinter.h>

#include <array>

namespace omega::drumtraks::print
{
// Everything printed on the front, in the pixels of a photograph of one from above. The frames round its groups are the
// face's own (tools/panel-art/render.py, DT_X, DT_Y).
inline constexpr omega::ui::PictureMap picture { 160.0f, 285.0f, 1456.0f / 1325.0f, 1.04f };
inline const juce::Colour ink { 0xfff0efe9 };

inline constexpr float keyRow = 793, runX = 304, accentX = 418, songLamps = 529, songSubLamps = 553, patternLamps = 1006, patternSubLamps = 1033;
inline constexpr std::array<float, 13> drumKeys { 541, 609, 675, 741, 807, 874, 940, 1008, 1075, 1143, 1211, 1278, 1346 };
inline constexpr std::array<float, 3> padColumns { 768, 818, 868 };
inline constexpr std::array<float, 4> padRows { 415, 465, 516, 566 };
inline constexpr std::array<float, 18> lampRows { 405, 417.5f, 430, 442.5f, 455.5f, 468, 480.5f, 493, 505.5f, 405, 417.5f, 430, 442.5f, 455.5f, 468, 480.5f, 493, 505.5f }; // the songs' nine, the patterns' nine
inline constexpr float volumeX = 306, tuningX = 424, instrumentKnobs = 688, masterX = 1295, metronomeY = 388, masterY = 518;

void paint (juce::Graphics&, const juce::String& title);
} // namespace omega::drumtraks::print
