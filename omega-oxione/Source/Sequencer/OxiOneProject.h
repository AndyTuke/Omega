#pragma once

#include "Sequencer/OxiOnePattern.h"

#include <Sequencer/PatternShelf.h>

#include <array>
#include <atomic>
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
    enum What : std::uint8_t { nothing, noteOn, noteOff, allOff };
    What what = nothing;
    std::uint8_t sequencer = 0, row = 0, note = 0, velocity = 0;
};
class ActionQueue // one writer, one reader
{
public:
    void push (const Action& a) noexcept
    {
        const auto in = head.load (std::memory_order_relaxed);
        const auto held = in - tail.load (std::memory_order_acquire);
        if (held >= size || (a.what == Action::noteOn && held >= size * 3 / 4)) // room is kept for the notes' ends
            return;
        items[in % size] = a;
        head.store (in + 1, std::memory_order_release);
    }
    bool pop (Action& a) noexcept
    {
        const auto out = tail.load (std::memory_order_relaxed);
        if (out == head.load (std::memory_order_acquire))
            return false;
        a = items[out % size];
        tail.store (out + 1, std::memory_order_release);
        return true;
    }

private:
    static constexpr unsigned size = 256;
    std::array<Action, size> items {};
    std::atomic<unsigned> head { 0 }, tail { 0 };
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
    ActionQueue actions;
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
