#pragma once

#include "Audio/Rd9Params.h"

#include <UI/PanelPrinter.h>

#include <array>

namespace omega::rd9::print
{
// The panel's places are measured on the owner's picture of the original, 2000 pixels wide.
// tools/panel-art/render.py (rd9_face) makes the case and the dark blocks by the same measure.
inline constexpr omega::ui::PictureMap picture { 40.0f, 45.0f, 1456.0f / 1920.0f, 640.0f / 1035.0f };
inline juce::Point<int> spot (float px, float py) { return picture.spot (px, py); }

inline const juce::Colour ink { 0xff3b3e45 }, block { 0xff4b4e56 }, cream { 0xfff1eee2 }, orange { 0xfff36a1e };

constexpr float stepX (int step) { return 474.0f + 85.0f * (float) step; }
inline constexpr float topRow = 332.0f, middleRow = 462.0f, lowRow = 593.0f, upperKeys = 596.0f, lowerKeys = 694.0f, stepRow = 928.0f, headingRow = 225.0f;

struct Place { float x, y; };
struct KnobPlace { Knob knob; const char* name; float x, y; };
inline constexpr KnobPlace knobs[] = {
    { accentLevel, "", 512, topRow },
    { bassTune, "TUNE", 622, topRow },         { bassLevel, "LEVEL", 704, topRow },
    { bassAttack, "ATTACK", 622, middleRow },  { bassDecay, "DECAY", 704, middleRow },
    { bassDepth, "P. DEPTH", 622, lowRow },    { bassPitch, "PITCH", 704, lowRow },
    { snareTune, "TUNE", 789, topRow },        { snareLevel, "LEVEL", 871, topRow },
    { snareTone, "TONE", 789, middleRow },     { snareSnappy, "SNAPPY", 871, middleRow },
    { lowTune, "TUNE", 956, topRow },          { lowLevel, "LEVEL", 1038, topRow },     { lowDecay, "DECAY", 956, middleRow },
    { midTune, "TUNE", 1123, topRow },         { midLevel, "LEVEL", 1205, topRow },     { midDecay, "DECAY", 1123, middleRow },
    { hiTune, "TUNE", 1290, topRow },          { hiLevel, "LEVEL", 1372, topRow },      { hiDecay, "DECAY", 1290, middleRow },
    { rimLevel, "LEVEL", 1457, topRow },       { clapLevel, "LEVEL", 1539, topRow },
    { hatTune, "TUNE", 1624, topRow },         { hatLevel, "LEVEL", 1706, topRow },
    { closedDecay, "CH DECAY", 1624, middleRow }, { openDecay, "OH DECAY", 1706, middleRow },
    { crashLevel, "LEVEL", 1790, topRow },     { rideLevel, "LEVEL", 1873, topRow },
    { crashTune, "CRASH TUNE", 1790, middleRow }, { rideTune, "RIDE TUNE", 1873, middleRow } };

// The drums' keys, in the order of Voice. ACCENT's is its heading.
struct KeyPlace { const char* name; float x, y; };
inline constexpr std::array<KeyPlace, numVoices> keys {{
    { "ACCENT", 515.5f, headingRow }, { "BASS DRUM", 662, lowerKeys }, { "SNARE DRUM", 830, lowerKeys }, { "LOW TOM", 997, lowerKeys }, { "MID TOM", 1164, lowerKeys },
    { "HI TOM", 1332, lowerKeys }, { "RIM SHOT", 1498, upperKeys }, { "CLAP", 1498, lowerKeys }, { "CLOSED", 1666, upperKeys }, { "OPEN", 1666, lowerKeys },
    { "CRASH", 1833, upperKeys }, { "RIDE", 1833, lowerKeys } }};

// Everything printed on the panel.
void paint (juce::Graphics&, const juce::String& title, const juce::String& line);
} // namespace omega::rd9::print
