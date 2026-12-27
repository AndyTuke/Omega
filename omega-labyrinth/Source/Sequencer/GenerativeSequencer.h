#pragma once

#include <Sequencer/Random.h>
#include <Sequencer/TimelineLock.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <type_traits>

namespace omega::labyrinth
{
constexpr int numSequencers = 2;
constexpr int stepsPerBank = 8;

// One sequence's contents: eight on/off bits per sequencer, each with the random voltage it
// stores, plus the settings that are saved and recalled with them.
struct Pattern
{
    std::array<std::array<std::uint8_t, stepsPerBank>, numSequencers> bits {};
    std::array<std::array<float, stepsPerBank>, numSequencers> volts {};
    std::array<int, numSequencers> length { stepsPerBank, stepsPerBank };
    std::array<int, numSequencers> writeOffset { 0, 0 }; // write head's distance ahead of the play head
    std::uint8_t chained = 0;
};

// Everything that makes a sequence reload exactly as it was left: plain data, saved with the project.
struct SequencerState
{
    std::int32_t version = 1;
    Pattern live;
    Pattern saved;              // the one BUFFER slot
    std::uint8_t hasSaved = 0;
    std::array<int, numSequencers> play { 0, 0 };       // the step that sounds on the next clock
    std::array<int, numSequencers> lastPlayed { 0, 0 };
    std::uint32_t randomState = 0x2545F491u;
};
static_assert (std::is_trivially_copyable_v<SequencerState>);

struct StepResult
{
    bool trigger = false; // the step that just sounded had its bit on
    float volts = 0.0f;   // the stored voltage of that step, -5 to +5, before range and quantiser
};

// Two generative bit sequencers (docs/labyrinth/design.md, "Sequencers"). Each is a ring of up
// to eight bits with a stored random voltage per bit. A play head sounds the ring on each clock;
// a write head, normally on the play head, flips bits (by button, jack or the corrupt dice) and
// stores a fresh random voltage when a bit turns on. Chained, both sequencers play one ring of
// up to sixteen steps, each with its own play head. No allocation; safe on the audio thread.
class GenerativeSequencers
{
public:
    GenerativeSequencers() { loadFactoryPattern(); }

    // The pre-populated pattern a new instrument starts with.
    void loadFactoryPattern();

    // --- Per clock ---

    // One clock for sequencer k: the write head does its work (flip if asked, corrupt dice),
    // then the play head sounds its step and moves on. corrupt is the knob, 0 to 1.
    StepResult tick (int k, float corrupt, bool flip);

    // --- Transport buttons ---

    void resetPlayHeads() noexcept;             // both back to step 1; write offsets are kept
    void advance() noexcept;                    // both one step, without sounding anything
    // The host's timeline: which pulse of the song has just been played (-1: none yet). The next clock sounds the one after it.
    void placeOnPulse (int k, std::int64_t lastPulse) noexcept
    {
        data.play[(size_t) k] = TimelineLock::wrap (lastPulse + 1, ringSize (k));
        data.lastPlayed[(size_t) k] = TimelineLock::wrap (std::max<std::int64_t> (0, lastPulse), ringSize (k));
    }
    void shortenLength (int k) noexcept;        // one step shorter, 1 wraps back to 8
    void rotate (int k) noexcept;               // BIT SHIFT: bits and voltages one step right
    void offsetSecondPlayHead() noexcept;       // chained BIT SHIFT 2: move SEQ2's play head alone
    void shiftWriteHead (int k) noexcept;       // write head one step ahead of the play head
    void flipNow (int k) noexcept;              // BIT FLIP while stopped: flip the bit under the write head
    void setChained (bool chained) noexcept;

    void saveBuffer() noexcept;
    void recallBuffer() noexcept;
    void clear() noexcept;                      // all bits off, voltages zero, lengths 8

    // --- State ---

    const SequencerState& state() noexcept
    {
        data.randomState = rng.getState();
        return data;
    }

    void setState (const SequencerState& newState) noexcept
    {
        data = newState;
        rng.setState (data.randomState);

        // A saved state is data from outside: keep every length in range before using it.
        for (auto* pattern : { &data.live, &data.saved })
            for (auto& length : pattern->length)
                length = std::clamp (length, 1, stepsPerBank);
        clampHeads();
    }

    int ringSize (int k) const noexcept { return data.live.chained ? data.live.length[0] + data.live.length[1] : data.live.length[(size_t) k]; }
    bool bitAt (int k, int ringIndex) const noexcept { return *bitCell (k, ringIndex) != 0; }
    float voltsAt (int k, int ringIndex) const noexcept { return *voltCell (k, ringIndex); }
    int playHead (int k) const noexcept { return data.play[(size_t) k]; }
    int lastPlayed (int k) const noexcept { return data.lastPlayed[(size_t) k]; }
    bool isChained() const noexcept { return data.live.chained != 0; }

    // A ring position maps to a bank and a step: the sequencer's own bank, or, chained, the
    // first sequencer's steps followed by the second's.
    void locate (int k, int ringIndex, int& bank, int& step) const noexcept;
    int writeHeadPosition (int k) const noexcept { return (data.play[(size_t) k] + data.live.writeOffset[(size_t) k]) % ringSize (k); }
    int bankLength (int bank) const noexcept { return data.live.length[(size_t) bank]; }
    bool bankBit (int bank, int step) const noexcept { return data.live.bits[(size_t) bank][(size_t) step] != 0; }

private:
    const std::uint8_t* bitCell (int k, int ringIndex) const noexcept;
    const float* voltCell (int k, int ringIndex) const noexcept;
    std::uint8_t* bitCell (int k, int ringIndex) noexcept;
    float* voltCell (int k, int ringIndex) noexcept;

    void writeHead (int k, float corrupt, bool flip) noexcept;
    void clampHeads() noexcept;

    SequencerState data;
    Random rng;
};
} // namespace omega::labyrinth
