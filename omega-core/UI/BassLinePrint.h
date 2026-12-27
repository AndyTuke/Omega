#pragma once

#include "Audio/BassLineParams.h"
#include "UI/PanelPrinter.h"

namespace omega::bassline::print
{
// Everything printed on the two bass line machines but the black blocks, which are the faces' own (tools/panel-art/render.py,
// TD_X and TD_Y). Places are measured on the owner's pictures at 1500 pixels wide, the case from 20 to 810 down.
inline constexpr omega::ui::PictureMap picture { 0.0f, 20.0f, 1456.0f / 1500.0f, 640.0f / 789.8f };
inline const juce::Colour ink { 0xff1d1d1c }, paper { 0xffc9c9c5 };

inline constexpr float knobRow = 193.0f, bigRow = 363.0f, lowKnobRow = 363.0f, headingRow = 264.0f, blackRow = 552.0f, blackLamp = 502.0f, whiteRow = 649.0f, whiteLamp = 599.0f;
inline constexpr float keyboard[13] { 388, 430, 470, 511, 552, 633, 675, 715, 756, 797, 838, 879, 960 }; // C to C
constexpr bool isBlack (int key) { return key == 1 || key == 3 || key == 6 || key == 8 || key == 10; }
inline constexpr float timeKeys[4] { 1042, 1124, 1205, 1287 }; // DOWN, UP, ACCENT, SLIDE
inline constexpr float plainSocketRow = 138.0f, moddedSocketRow = 96.0f, gateLampRow = 263.0f;
constexpr float plainSocket (int i) { return 784.5f + 72.3f * (float) i; }
constexpr float moddedSocket (int i) { return i < 3 ? 567.5f + 63.0f * (float) i : 881.5f + 62.9f * (float) (i - 3); }

// Where the same things stand on each.
struct Places { float tempo, wave, group, mode, volume; };
constexpr Places placesOf (Model m) { return m == plain ? Places { 93, 257, 452, 692, 1406 } : Places { 181, 320, 494, 692, 1320 }; }
struct Word { float dx, y; const char* name; };
inline constexpr Word groupPlaces[7] { { -77, 363, "1" }, { -67, 325, "2" }, { -39, 297, "3" }, { 0, 287, "4" }, { 38, 297, "5" }, { 66, 325, "6" }, { 77, 363, "7" } }; // from the knob

void paint (juce::Graphics&, Model, const juce::String& title, const juce::String& line, const juce::String& side);
} // namespace omega::bassline::print
