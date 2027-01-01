#pragma once

#include "Sequencer/DrumtraksMemory.h"
#include "Sequencer/DrumtraksPlayer.h"

#include <array>
#include <cstdint>

namespace omega::drumtraks
{
// Every key on the front; keyDrum and the twelve after it are the drums'.
enum Key
{
    key0, key9 = 9, keyLess, keyMore, keySongs, keyEnter, keyPatterns, keySlower, keyFaster, keyRun, keyAccent, keyDrum,
    numKeys = keyDrum + (int) numDrums
};
constexpr Key keyOf (int drum) noexcept { return (Key) (keyDrum + drum); }

// What the two SELECT keys go through, in the order of their lamps.
enum Function
{
    songNumber, eraseSong, copySong, buildSong, buildPattern, buildVolume, buildTempo, insertStep, deleteStep,
    patternNumber, recordMode, eraseInstrument, errorCorrect, swingPercent, timeSignature, numMeasures, erasePattern, copyPattern,
    numFunctions
};
constexpr bool isOfSongs (Function f) noexcept { return f < patternNumber; }
constexpr bool isBuilding (Function f) noexcept { return f > buildSong && f < patternNumber; }
constexpr bool isOfRecording (Function f) noexcept { return f >= recordMode && f <= errorCorrect; }
// The lamps alight, a bit each: one further in keeps the one it belongs to.
constexpr std::uint32_t lampsOf (Function f) noexcept
{
    return 1u << f | (isBuilding (f) ? 1u << buildSong : 0u) | (isOfRecording (f) ? 1u << recordMode : 0u);
}

// The two displays, two places each. ']' is the little hook that points up, '[' the one that points down.
using Display4 = std::array<char, 4>;

// The keys and the displays, as the original's manual tells it: choosing, recording's settings, and building songs. It works on
// the memory it is handed. No clock, no sound, no JUCE.
class DrumtraksComposer
{
public:
    struct Answer
    {
        bool changed = false;  // the memory
        bool switched = false; // between patterns and songs
    };
    // together: with its neighbour, as both arrows are for the memory left. tempo: the panel's, its place in the table.
    Answer press (Key, bool together, Memory&, bool running, int tempo) noexcept;
    void release (Key) noexcept;
    void stopped() noexcept;             // recording is over
    void showFor (const Memory&) noexcept; // after the memory was replaced

    Function function() const noexcept { return now; }
    bool setsSongTempo() const noexcept { return now == buildTempo && place == 0; } // SLOWER and FASTER are the song's just now
    Display4 display (const Memory&, const DrumtraksPlayer&, bool running, int beatsPerMinute) const noexcept;

private:
    void go (Function) noexcept;
    Answer digit (int, Memory&) noexcept;
    Answer step (int by, Memory&, bool running) noexcept;
    Answer enter (Memory&) noexcept;
    bool put (Step, Memory&) noexcept;
    Answer toSongs (Memory&, bool songs) noexcept;

    Function now = patternNumber;
    int typed = -1;               // the first of two digits
    int place = 0, change = 0;    // in the song being built, and the change being chosen
    bool pending = false, showsMemory = false, showsTempo = false;
};
} // namespace omega::drumtraks
