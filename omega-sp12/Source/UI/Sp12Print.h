#pragma once

#include <UI/PanelPrinter.h>

#include <array>

namespace omega::sp12::print
{
// Everything printed on the front, in the panel's own pixels: across as the maker's drawing has it, down closer together where
// the original is taller than a rack panel. The groups themselves are the face's own (tools/panel-art/render.py, sp12_face).
inline constexpr omega::ui::PictureMap picture { 0.0f, 0.0f, 1.0f, 1.0f };
inline const juce::Colour ink { 0xffeeeee8 }, navy { 0xff23264f };

inline constexpr float moduleKeys = 118, moduleLamps = 91;                                // SET-UP, CASSETTE/DISK, SYNC, SAMPLE
inline constexpr std::array<float, 4> moduleX { 78, 372, 683, 842 };
inline constexpr float gainX = 984, modeX = 78, modeLampX = 124, programKeys = 320;
inline constexpr float keysY = 573;                                                        // the play keys
constexpr float column (int i) { return 344.0f + 91.0f * (float) i; }                     // of the eight keys, sliders and play keys
inline constexpr std::array<float, 3> performLamps { 428, 452, 476 };
inline constexpr std::array<float, 4> bankLamps { 609, 591, 555, 537 };                   // 1 at the bottom
inline constexpr float sliderMiddle = 454, sliderLength = 92, lampColumn = 124;
inline constexpr std::array<float, 4> masterKeys { 1141, 1217, 1293, 1369 };
inline constexpr float masterRow = 186, knobsY = 260, mixX = 1186, metronomeX = 1324;
inline constexpr std::array<float, 3> padColumns { 1187, 1255, 1323 };
inline constexpr std::array<float, 4> padRows { 346, 389, 432, 475 };
inline constexpr float tapX = 1165, runX = 1262, recordX = 1361;

void paint (juce::Graphics&, const juce::String& title, const juce::String& underTitle);
} // namespace omega::sp12::print
