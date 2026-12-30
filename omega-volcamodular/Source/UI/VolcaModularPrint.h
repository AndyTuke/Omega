#pragma once

#include <UI/NoteKeyEditor.h>

#include <span>

namespace omega::volcamodular
{
// Every place is in the pixels of the owner's picture, 1600 wide, and the same map is in tools/panel-art/render.py.
inline constexpr omega::ui::PictureMap picture { 0.0f, 0.0f, 1456.0f / 1600.0f, 640.0f / 952.0f };

namespace place
{
inline constexpr float knobRow = 311, lowerRow = 428;
inline constexpr float ratioX = 165, modX = 330, foldX = 248, holdX = 542, riseX = 707, gateOneX = 882, gateTwoX = 1047, scalingX = 966, spaceX = 1261, volumeX = 1424, clockX = 381, clockY = 104;
inline constexpr float buttons[4] = { 1035, 1181, 1326, 1470 }, buttonY = 543;
inline constexpr float keyX = 117, keyStep = 90.7f, keyY = 716, lampY = 817, socketY = 104;
inline constexpr float lampX = 788, lampYs[2] = { 80, 126 }; // WOGGLE's

// The pins stand a little further apart than on the original, or two plugs would not fit side by side.
inline constexpr float pinX = 25.3f, pinY = 34.2f, firstRow = 104, secondRow = 203, outputRow = 514;

inline constexpr float pinCell = 23.0f; // of the block on the face, in the panel's own pixels, with an edge of 1 round them all
// A block of pins, by its middle, and what is in it from left to right and from the top down.
struct PinBlock { float x, y; int across, down; std::span<const char* const> ids; int inputs; }; // the first so many of each row (or, in one column, of all) are inputs
inline constexpr const char* sourcePins[] = { "pitch", "ratio", "fold", "mod", "modulator", "carrier" };
inline constexpr const char* sequencePins[] = { "clock", "fourth", "third", "half", "gateOut", "pitchOut" };
inline constexpr const char* holdPins[] = { "gate", "attack", "release" };
inline constexpr const char* risePins[] = { "trigger", "shape", "time" };
inline constexpr const char* holdOuts[] = { "ahrOut", "ahrInverted", "ahrEnd" };
inline constexpr const char* riseOuts[] = { "riseOut", "riseInverted", "riseEnd" };
inline constexpr const char* wogglePins[] = { "sample", "stepped", "hold", "smooth" };
inline constexpr const char* splitPins[] = { "split1", "split1a", "split1b", "split2", "split2a", "split2b" };
inline constexpr const char* cvPins[] = { "cvOut", "cvPitch" };
inline constexpr const char* gateOnePins[] = { "lpg1", "lpg1Level", "lpg1Out" };
inline constexpr const char* gateTwoPins[] = { "lpg2", "lpg2Level", "lpg2Out" };
inline constexpr const char* utilityPins[] = { "a", "b", "c" };
inline constexpr const char* sumPins[] = { "sum", "difference" };
inline constexpr const char* spacePins[] = { "space", "amount", "spaceOut" };
inline constexpr PinBlock blocks[] =
{
    { 248, secondRow, 6, 1, sourcePins, 4 },
    { 533, firstRow, 6, 1, sequencePins, 1 },
    { holdX, secondRow, 3, 1, holdPins, 3 },
    { riseX, secondRow, 3, 1, risePins, 3 },
    { holdX, outputRow, 3, 1, holdOuts, 0 },
    { riseX, outputRow, 3, 1, riseOuts, 0 },
    { 697, firstRow, 2, 2, wogglePins, 1 },
    { 911, firstRow, 3, 2, splitPins, 1 },
    { 1038, firstRow, 1, 2, cvPins, 0 },
    { gateOneX, secondRow, 3, 1, gateOnePins, 2 },
    { gateTwoX, secondRow, 3, 1, gateTwoPins, 2 },
    { 864, 434, 1, 3, utilityPins, 1 },
    { 1063, 420, 1, 2, sumPins, 0 },
    { 1340, secondRow, 3, 1, spacePins, 2 },
};
// Ours, on the bare slope under the keys: the sequence's length, and which sixteen of its steps the keys are
inline const omega::ui::TouchKeyEditor::PageStrip pages { .y = 893, .lampY = 903, .ink = juce::Colour (0xffe6eaf4), .keyRest = juce::Colour (0xff24386c), .keyLit = juce::Colour (0xffff8080), .lamp = juce::Colour (0xffff4038), .keyHeight = 25 };
} // namespace place

inline constexpr bool isWhiteKey (int key) noexcept { return ((1u << 1 | 1u << 4 | 1u << 6 | 1u << 9 | 1u << 11 | 1u << 13) >> key & 1u) != 0; } // the sharps of a keyboard from A

void printPanel (juce::Graphics&, const juce::String& title);
} // namespace omega::volcamodular
