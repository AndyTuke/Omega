#pragma once

#include "Sequencer/Sq64Pattern.h"

#include <Sequencer/ActionQueue.h>
#include <Sequencer/PatternShelf.h>

#include <array>
#include <cstdint>
#include <memory>
#include <mutex>

namespace omega::sq64
{
inline constexpr int numProjects = 64, chainLength = 16;

// A project: every pattern of every line, and each track's chain of them. Edited in place while it plays; swapped whole when
// another is loaded.
struct Content
{
    std::array<std::array<Pattern, numPatterns>, numLines> patterns;
    std::array<Cell<std::uint8_t>, numLines> chosen {};                              // the pattern each line plays
    std::array<std::array<Cell<std::uint8_t>, chainLength>, numTracks> chains {};    // from 1; 0: the end of the chain
    std::array<Cell<std::uint8_t>, numTracks> isChained {};                          // whether the track plays its chain
    Cell<std::uint64_t> name { 0 };

    int lengthOf (int track) const noexcept { int n = 0; while (n < chainLength && chains[(size_t) track][(size_t) n] != 0) ++n; return n; }
    // The longest of a track's patterns: a drum pattern lasts as long as its longest line.
    double beatsOf (int track, int pattern) const noexcept
    {
        double most = 0.0;
        for (int line = track; line < (track == drumTrack ? numLines : track + 1); ++line)
            most = std::max (most, patterns[(size_t) line][(size_t) pattern].roundBeats());
        return most;
    }
};

// When a pattern chosen while it plays takes over.
namespace launchAt { enum : int { patternEnd, bar, beat, atOnce, count };
inline constexpr const char* names[count] = { "PTN END", "BAR", "BEAT", "NOW" }; }

enum class PitchMode { hertzPerVolt, v026, v032, v1, v12, count };
inline constexpr const char* pitchModeNames[] = { "Hz/V", "0.26V/o", "0.32V/o", "1V/oct", "1.2V/o" };
enum class Keyboard { keys, iso, octaves, count };
inline constexpr const char* keyboardNames[] = { "KEYS", "ISO", "OCTAVE" };
enum class KeysDo { transpose, overdub, overwrite, count };
inline constexpr const char* keysDoNames[] = { "TRANSPOSE", "OVERDUB", "OVERWRITE" };
enum class DrumPads { four, fourUp, velocity, eight, count };
inline constexpr const char* drumPadNames[] = { "4x4-A", "4x4-B", "16+VEL", "8x2" };
inline constexpr std::array recordTo { 0.0, 0.125, 0.25, 0.5, 1.0 }; // parts of a step
inline constexpr const char* recordToNames[] = { "NONE", "1/8 STEP", "1/4 STEP", "1/2 STEP", "1/1 STEP" };
inline constexpr std::array syncRates { 2, 4, 12, 24, 48 }; // to a quarter note; the input has no 2

// GLOBAL: how the device is wired up. It belongs to no project.
struct Globals
{
    struct Melody
    {
        Cell<std::uint8_t> gateFalls { 0 }, gateIsTen { 1 }, pitchMode { (std::uint8_t) PitchMode::v1 }, zeroNote { 36 }, modVolts { 50 }; // the last in tenths
        Cell<std::int8_t> pitchBias { 0 }, modBias { 0 };                                                                                 // hundredths of a volt
        Cell<std::uint8_t> receives { 0 }, sends { 0 };                                                                                   // MIDI channel, 0 to 15
    };
    struct Drum
    {
        Cell<std::uint8_t> gateFalls { 0 }, receives { 9 }, sends { 9 }, note { 36 };
        Cell<std::uint8_t> hears { 0 }; // the note that plays it, from 1; 0: the one it sends
    };
    std::array<Melody, numMelody> melody;
    std::array<Drum, numDrums> drums;
    Cell<std::uint8_t> drumGateIsTen { 1 };
    Cell<std::uint8_t> syncIn { 1 }, syncInFalls { 0 }, syncOut { 1 }, syncOutFalls { 0 };
    Cell<std::uint8_t> programFrom { 0 }, sendsProgram { 0 }; // MIDI channel from 1; 0: any, and none
    Cell<std::uint8_t> showsValues { 0 }, keyboard { 0 }, keysDo { 0 }, drumPads { 0 }, recordTo { 0 };
    Cell<std::uint8_t> controlChannel { 0 }, controlMap { 0 };

    Globals()
    {
        for (std::size_t t = 0; t < numMelody; ++t)
            melody[t].receives = melody[t].sends = (std::uint8_t) t;
        // The notes of the usual drum map, in the order a kit is played.
        constexpr std::array<std::uint8_t, numDrums> kit { 36, 38, 42, 46, 39, 37, 45, 48, 41, 43, 47, 50, 49, 51, 56, 54 };
        for (std::size_t d = 0; d < numDrums; ++d)
            drums[d].note = kit[d];
    }
};

// A few steps of a line round and round while they are on. It is a way of playing, so it is not saved.
namespace loopRates { struct Rate { const char* name; double speed; };
inline constexpr std::array all { Rate { "1/64", 1.0 / 64 }, Rate { "1/32", 1.0 / 32 }, Rate { "1/16", 1.0 / 16 }, Rate { "1/8", 0.125 }, Rate { "1/4", 0.25 }, Rate { "1/2", 0.5 },
    Rate { "1x", 1.0 }, Rate { "2x", 2.0 }, Rate { "3x", 3.0 }, Rate { "4x", 4.0 }, Rate { "6x", 6.0 }, Rate { "8x", 8.0 }, Rate { "12x", 12.0 }, Rate { "16x", 16.0 } };
inline constexpr int usual = 6; }
struct Loop
{
    Cell<std::uint64_t> steps { 0 }; // bit by bit; none: no loop
    Cell<std::uint8_t> rate { loopRates::usual }, luck { 0 }, goesOnFromThere { 0 };
};

// Something that happens at a moment, from the window to the audio thread.
struct Action
{
    enum What : std::uint8_t { nothing, noteOn, noteOff, allOff, playPattern, playSlot, resync, control, controlNote };
    What what = nothing;
    std::uint8_t line = 0, first = 0, second = 0; // a note and its velocity; a pattern; a chain's slot; of the last two the MIDI channel, a number and a value
    bool needsEnd() const noexcept { return what == noteOn; }
};

// Everything the device holds besides its host parameters. Cells may be read and written from any thread; whoever swaps the
// project holds the lock, which the audio thread never touches.
struct Project
{
    mutable std::recursive_mutex lock;
    PatternShelf<Content> shelf { 1 };
    Content& content() { return shelf.edited (0); }
    const Content& content() const { return shelf.edited (0); }
    Globals globals;
    std::array<Loop, numLines> loops;
    ActionQueue<Action> actions;

    // The panel's state, as the audio thread needs it.
    Cell<std::uint8_t> launch { launchAt::patternEnd }, slotLaunch { launchAt::patternEnd };
    Cell<std::uint8_t> isRecording { 0 };                  // writes what is played while it runs
    Cell<std::int8_t> stepLine { -1 };                     // the line that is being recorded step by step, or -1
    Cell<std::uint8_t> stepAt { 0 };                       // and the step that waits
    std::array<Cell<std::int8_t>, numMelody> transposed {}; // by the last key, with the keyboard's TRANSPOSE

    // What the audio thread says for the panel: the pattern and step each line is on, and each chain's slot; -1: none.
    std::array<Cell<std::int8_t>, numLines> patternOn {}, stepOn = noneYet<numLines>();
    std::array<Cell<std::int8_t>, numTracks> slotOn = noneYet<numTracks>(), slotNext = noneYet<numTracks>();
    std::array<Cell<std::uint8_t>, numLines> isWaiting {}; // for its next pattern to come

    template <std::size_t N> static std::array<Cell<std::int8_t>, N> noneYet() { std::array<Cell<std::int8_t>, N> all; all.fill (Cell<std::int8_t> { (std::int8_t) -1 }); return all; }
    void letGo() noexcept
    {
        for (auto& l : loops)
            l.steps = 0;
        for (auto& t : transposed)
            t = 0;
    }
};
} // namespace omega::sq64
