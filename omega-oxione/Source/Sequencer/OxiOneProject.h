#pragma once

#include "Sequencer/OxiOneGroove.h"
#include "Sequencer/OxiOneSong.h"

#include <Sequencer/ActionQueue.h>
#include <Sequencer/PatternShelf.h>

#include <array>
#include <memory>
#include <mutex>

namespace omega::oxione
{
inline constexpr int numCvs = 8, numGates = 8;

// What an output socket carries.
struct CvSocket
{
    enum Type { pitch, velocity, firstSource, numTypes = firstSource + numModSources }; // the last ten: its MOD lanes and LFOs
    Cell<std::uint8_t> sequencer { 0 }, type { pitch }, voice { 0 }; // sequencer: 1 to 8, or 0 for none
    Cell<std::int8_t> offset { 0 };                                 // semitones
};
struct GateSocket
{
    enum Type { trig, clock, accent, over, numTypes }; // over: while a lane or an LFO is above the threshold; voice says which
    Cell<std::uint8_t> sequencer { 0 }, type { trig }, voice { 0 }, division { sixteenths }, threshold { 100 };
    Cell<std::uint8_t> falls { 0 }; // an S-trigger: down for a note
};

// What a voltage input moves.
struct CvInput
{
    Cell<std::uint8_t> sequencer { 0 }, to { 0 }, sends { 0 }; // 1 to 8, or 0: the one that is shown
    Cell<std::int8_t> amount { 100 };
};

// When a loaded pattern takes over.
namespace launchAt { enum : int { patternEnd, halfBar, bar, bars2, bars4, bars8, atOnce, count };
inline constexpr const char* names[count] = { "P.End", "1/2Br", "1 Bar", "2 Bar", "4 Bar", "8 Bar", "Now" };
inline constexpr double beats[count] = { 0.0, 2.0, 4.0, 8.0, 16.0, 32.0, 0.0 }; }

// Something that happens at a moment, from the window to the audio thread.
struct Action
{
    enum What : std::uint8_t { nothing, noteOn, noteOff, allOff, playSlot }; // the last: note is the song's column
    What what = nothing;
    std::uint8_t sequencer = 0, row = 0, note = 0, velocity = 0;
    bool needsEnd() const noexcept { return what == noteOn; }
};

// A few steps of a line round and round, while it is on; the line goes on being where it would be, and is there again after.
struct Loop
{
    Cell<std::uint8_t> isOn { 0 }, first { 0 }, length { 1 }, rate { 0 }; // the last from 1, a division; 0: as the line's
};

// Everything the device holds besides its host parameters. Cells and steps may be read and written from any thread; whoever
// loads, saves or swaps patterns holds the lock, which the audio thread never touches.
struct Project
{
    Project()
    {
        for (size_t s = 0; s < numSequencers; ++s)
        {
            setUp (playing.edited (s), (int) s);
            cvs[s].sequencer = gates[s].sequencer = (std::uint8_t) (s + 1);
        }
    }
    static void setUp (Pattern& p, int sequencer)
    {
        for (size_t row = 0; row < numRows; ++row)
        {
            p.tracks[row].channel = (std::uint8_t) sequencer;
            p.tracks[row].note = (std::uint8_t) (36 + row);
        }
    }

    mutable std::recursive_mutex lock;
    PatternShelf<Pattern> playing { numSequencers };
    std::array<std::array<std::unique_ptr<Pattern>, numSlots>, numSequencers> saved; // the writers' only
    std::array<Cell<std::uint8_t>, numSequencers> slot {};                          // the one last loaded or saved
    std::array<Cell<std::int8_t>, numSequencers> nudge {};                          // milliseconds late, or early
    std::array<CvSocket, numCvs> cvs;
    std::array<GateSocket, numGates> gates;
    std::array<CvInput, 2> inputs;
    Cell<std::uint8_t> launch { launchAt::patternEnd }, clockIn { 0 }, clockOut { 0 }; // the last two: index of clockRates

    // The panel's keys, as the audio thread needs them.
    Cell<std::uint8_t> selected { 0 }, selectedRow { 0 }, flowHeld { 0 }, recording { 0 }, stepRecording { 0 }, recordsLoose { 0 }, recordRow { 0xff };
    Cell<int> recordStep { 0 }; // where step recording writes next
    Cell<std::uint8_t> latch { 0 }, roll { 0 };   // the keyboard's: keys stay down; from 1, one of rollRates
    std::array<std::array<std::array<Cell<std::uint8_t>, Lane::numKinds>, numMatrixTracks>, numSequencers> lanesAt {}; // for the panel, where each is
    ActionQueue<Action> actions;

    // ---- Playing with it: gone with the window's next BACK, or with the next project
    std::array<std::array<Loop, numRows>, numSequencers> loops;
    std::array<Cell<std::int8_t>, numSequencers> turned {}; // steps to the right
    std::array<Cell<std::uint8_t>, numSequencers> fill {};  // of drums: 0 to 12
    void letGo() noexcept
    {
        for (auto& s : loops)
            for (auto& l : s)
                l.isOn = 0;
        for (auto& t : turned)
            t = 0;
        for (auto& f : fill)
            f = 0;
    }

    // ---- The feel of all eight
    Cell<std::uint8_t> groove { 0 }, grooveLength { 16 }; // the first from 1; 0: none
    Cell<std::int8_t> grooveAccent { 100 }, grooveTime { 100 };

    // ---- Songs. The writers'; the audio thread plays the plan that is made of the one chosen.
    std::array<Song, numSongs> songs;
    int songOn = 0;
    bool songIsArmed = false;
    PatternShelf<SongPlan> plan { 1 };
    std::array<Cell<std::int8_t>, numSequencers> columnOn = noColumns(), columnNext = noColumns(); // for the panel; -1: none
    static std::array<Cell<std::int8_t>, numSequencers> noColumns() { std::array<Cell<std::int8_t>, numSequencers> all; all.fill ((std::int8_t) -1); return all; }
    Song& song() noexcept { return songs[(size_t) songOn]; }
    void refreshSong() // after any change to the song, to a pattern it plays or to whether it is armed; under the lock
    {
        auto fresh = std::make_unique<SongPlan>();
        fresh->isOn = songIsArmed;
        fresh->song = song();
        for (size_t s = 0; songIsArmed && s < numSequencers; ++s)
            for (const auto& place : fresh->song.lanes[s])
                if (const int n = place.pattern - 1; n >= 0 && n < numSlots && saved[s][(size_t) n] != nullptr && fresh->patterns[s][(size_t) n] == nullptr)
                    fresh->patterns[s][(size_t) n] = std::make_unique<Pattern> (*saved[s][(size_t) n]);
        plan.put (0, std::move (fresh));
    }
    bool inSong (int s) const noexcept { return songIsArmed && columnOn[(size_t) s] >= 0; }
    // The pattern a sequencer is playing, to show and to edit: the song's, or its own.
    Pattern& shown (int s)
    {
        if (inSong (s) && song().lanes[(size_t) s][(size_t) columnOn[(size_t) s]].pattern != SongSlot::blank)
            return plan.edited (0).of (s, columnOn[(size_t) s]);
        return playing.edited ((size_t) s);
    }
    // Recording a lane from its knob: the value as it is turned, while a hand is on it.
    static constexpr int noHand = 1000;
    std::array<Cell<std::int16_t>, numModLanes> hands = noHands();
    std::array<Cell<std::int16_t>, numModLanes> lanesOn {}; // for the panel, where the shown sequencer's lanes are
    Cell<std::uint64_t> handChord { Chord().packed() };       // what a key plays on a chord sequencer
    std::array<Cell<std::uint64_t>, 12> keptChords;           // the player's own: a chord with its root above it, or 0
    static std::array<Cell<std::int16_t>, numModLanes> noHands() { std::array<Cell<std::int16_t>, numModLanes> all; all.fill ((std::int16_t) noHand); return all; }
    static std::uint64_t kept (const Chord& c, int root) noexcept { return c.packed() | (std::uint64_t) (root + 1) << 32; }
    static int rootOf (std::uint64_t kept) noexcept { return (int) (kept >> 32 & 255) - 1; }
};
struct ClockRate { const char* name; int pulses; }; // to a quarter note
inline constexpr std::array clockRates { ClockRate { "24PPQN", 24 }, ClockRate { "1PP16", 4 }, ClockRate { "2PPQ", 2 }, ClockRate { "1PPQ", 1 } };
} // namespace omega::oxione
