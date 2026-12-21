#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <type_traits>

namespace omega::mother32
{
inline constexpr int maxSteps = 32;
inline constexpr int numBanks = 8, patternsPerBank = 8, numPatterns = numBanks * patternsPerBank;

// One step of a pattern. The gate length is in eighths of the step (8 is a tie: the gate carries on
// into the next step without retriggering); the ratchet repeats the step 1 to 4 times.
struct Step
{
    std::uint8_t note = 36;          // a MIDI note number
    std::uint8_t gateLength = 4;     // 1 to 8
    std::uint8_t ratchet = 1;        // 1 to 4
    std::uint8_t rest = 0, accent = 0, glide = 0;
};

struct Pattern
{
    std::array<Step, maxSteps> steps {};
    std::uint8_t length = 8;         // 1 to 32: where the pattern ends (SET END)
    std::uint8_t padding[3] {};
};

// Everything the sequencer remembers: 64 patterns in 8 banks of 8. Plain data, so it can be copied
// between the audio thread and the host's save and load, and stored in a project byte for byte.
struct SequencerState
{
    std::uint32_t version = 1;
    std::int32_t selected = 0;       // the pattern now playing, 0 to 63
    std::array<Pattern, numPatterns> patterns {};
};
static_assert (std::is_trivially_copyable_v<SequencerState>);

// A fresh state: pattern 1 holds a short bass line to play with, the rest are a flat eight-step line.
SequencerState makeDefaultState();

// The panel's buttons, as the sequencer's logic sees them.
enum class PanelButton
{
    runStop, reset, pattern, kbMode, stepMode, page1, page2, page3, page4, setEnd,
    step1, step2, step3, step4, step5, step6, step7, step8,
    noteUp, noteDown, gateUp, gateDown, ratchetUp, ratchetDown, glide, accent, rest,
    numButtons
};

// What pressing a button asks of the engine beyond editing the pattern.
struct PanelAction
{
    bool toggleRun = false, reset = false;
};

// The sequencer's panel logic with no audio in it: the KB and STEP modes, the page of eight steps
// being shown, the step selected for editing, SET END, pattern and bank selection, and recording.
// SHIFT turns the run, reset and pattern buttons into REC, ACCENT and BANK, and a step button into
// "select this step for editing". The edit buttons (note, gate length, ratchet, glide, accent, rest)
// act on the selected step.
class SequencerPanel
{
public:
    explicit SequencerPanel (SequencerState& stateToEdit) : state (stateToEdit) {}

    PanelAction press (PanelButton, bool shift) noexcept;

    // A key played from the keyboard or MIDI. Returns true if the note was written into the pattern
    // (recording, or editing a selected step in STEP mode) rather than just played.
    bool writeNote (int midiNote, bool running, int playingStep) noexcept;

    Pattern& pattern() noexcept { return state.patterns[(size_t) state.selected]; }
    const Pattern& pattern() const noexcept { return state.patterns[(size_t) state.selected]; }

    bool stepMode = true;           // STEP mode (true) or KB mode
    bool recording = false;
    bool accentArmed = false;       // the next recorded notes carry an accent
    bool setEndArmed = false;
    int patternSelect = 0;          // 0 none, 1 the next step button picks a pattern, 2 a bank
    int page = 0;                   // which eight steps the step buttons address
    int editStep = -1;              // the step selected for editing, or -1
    int writeIndex = 0;             // where the next recorded note goes while stopped
    int bank = 0;

private:
    SequencerState& state;
};
} // namespace omega::mother32
