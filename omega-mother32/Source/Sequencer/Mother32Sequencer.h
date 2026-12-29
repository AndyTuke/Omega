#pragma once

#include <Sequencer/NotePatterns.h>

namespace omega::mother32
{
inline constexpr int maxSteps = NotePattern::maxSteps;
inline constexpr int numBanks = NotePatternMemory::banks, patternsPerBank = NotePatternMemory::patternsPerBank, numPatterns = NotePatternMemory::count;
using Step = NoteStep;
using Pattern = NotePattern;
using SequencerState = NotePatternMemory;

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
