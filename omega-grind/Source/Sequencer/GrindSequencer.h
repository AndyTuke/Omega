#pragma once

#include <Sequencer/NotePatterns.h>

#include <algorithm>
#include <cstdint>

namespace omega::grind
{
inline constexpr int numKeys = 13; // the panel's small keyboard, C to C
constexpr int whiteKeyOf (int key) { constexpr int places[numKeys] { 0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6, 7 }; return places[key]; } // -1: a black one

// The panel's buttons that do something once, as the sequencer's logic sees them.
enum class PanelButton { playStop, reset, hold, setEnd, page, left, right, record, gateUp, gateDown, ratchetUp, ratchetDown, glide, clear, numButtons };

// What the sequencer's keys do, with no audio in it: the page of eight steps they stand for, the step being edited, SET END
// and recording. In step mode a key switches its step on or off, and SHIFT and a key picks the step to edit: then the keys
// are notes for it, HOLD makes it a rest and RESET accents it. In keyboard mode the keys play, and are written while recording.
class SequencerPanel
{
public:
    explicit SequencerPanel (NotePatternMemory& m) : memory (m) {}

    struct Action { bool toggleRun = false, reset = false; };
    Action press (PanelButton b, bool shift, bool stepMode) noexcept
    {
        Action action;
        auto& p = memory.pattern();
        auto* s = editStep >= 0 ? &p.steps[(size_t) editStep] : nullptr;
        const auto turned = [] (std::uint8_t& value, int by, int highest) { value = (std::uint8_t) std::clamp (value + by, 1, highest); };
        switch (b)
        {
            case PanelButton::playStop: action.toggleRun = true; break;
            case PanelButton::reset:
                if (shift)
                {
                    const bool on = std::any_of (p.steps.begin(), p.steps.begin() + p.length, [] (const NoteStep& x) { return x.accent == 0; });
                    for (auto& x : p.steps)
                        x.accent = on ? 1 : 0;
                }
                else if (s != nullptr)
                    s->accent ^= 1;
                else if (recording)
                    accentArmed = ! accentArmed;
                else
                {
                    action.reset = true;
                    writeAt = 0;
                }
                break;
            case PanelButton::hold: // the level of the key holds the step; pressed while editing it is a rest
                if (s != nullptr)
                    s->rest ^= 1;
                else if (recording && ! stepMode && ! running)
                {
                    p.steps[(size_t) writeAt].rest = 1;
                    writeOn();
                }
                break;
            case PanelButton::setEnd: setEndArmed = ! setEndArmed; break;
            case PanelButton::page:
                page = (page + 1) % pages;
                editStep = -1;
                break;
            case PanelButton::left: case PanelButton::right:
            {
                const int by = b == PanelButton::left ? -1 : 1;
                if (editStep >= 0)
                {
                    editStep = (editStep + by + NotePattern::maxSteps) % NotePattern::maxSteps;
                    page = editStep / 8;
                }
                else
                    page = (page + by + pages) % pages;
                break;
            }
            case PanelButton::record:
                recording = ! recording;
                writeAt = 0;
                accentArmed = false;
                break;
            case PanelButton::gateUp:      if (s != nullptr) turned (s->gateLength, 1, 8); break;
            case PanelButton::gateDown:    if (s != nullptr) turned (s->gateLength, -1, 8); break;
            case PanelButton::ratchetUp:   if (s != nullptr) turned (s->ratchet, 1, 4); break;
            case PanelButton::ratchetDown: if (s != nullptr) turned (s->ratchet, -1, 4); break;
            case PanelButton::glide:       if (s != nullptr) s->glide ^= 1; break;
            case PanelButton::clear:
                p = NotePattern();
                editStep = -1;
                break;
            case PanelButton::numButtons: break;
        }
        return action;
    }

    // A key of the panel. True if it was about the pattern; false if it is a note to play.
    bool keyDown (int key, int note, bool shift, bool stepMode, int playing) noexcept
    {
        const int white = whiteKeyOf (key), place = page * 8 + white;
        auto& p = memory.pattern();
        if (setEndArmed && white >= 0)
        {
            p.length = (std::uint8_t) (place + 1);
            setEndArmed = false;
            return true;
        }
        if (! stepMode)
            return writeNote (note, stepMode, playing);
        if (shift)
        {
            if (white >= 0)
                editStep = editStep == place ? -1 : place;
        }
        else if (editStep >= 0)
            writeNote (note, stepMode, playing);
        else if (white >= 0)
            p.steps[(size_t) place].rest ^= 1;
        return true;
    }

    // A note from anywhere: true if it was written into the pattern rather than just played.
    bool writeNote (int note, bool stepMode, int playing) noexcept
    {
        auto& p = memory.pattern();
        note = std::clamp (note, 0, 127);
        if (stepMode && editStep >= 0)
        {
            auto& s = p.steps[(size_t) editStep];
            s.note = (std::uint8_t) note;
            s.rest = 0;
            return true;
        }
        if (stepMode || ! recording)
            return false;
        auto& s = p.steps[(size_t) (running ? std::clamp (playing, 0, p.length - 1) : writeAt)];
        s.note = (std::uint8_t) note;
        s.rest = 0;
        s.accent = accentArmed ? 1 : 0;
        if (! running)
            writeOn();
        return true;
    }

    // The pattern or the way the keys work has changed.
    void leaveStep() noexcept { editStep = -1; setEndArmed = false; writeAt = 0; }

    static constexpr int pages = NotePattern::maxSteps / 8;
    bool recording = false, running = false, accentArmed = false, setEndArmed = false;
    int page = 0;      // which eight steps the keys stand for
    int editStep = -1; // the step being edited, or -1
    int writeAt = 0;   // where the next recorded note goes while stopped

private:
    void writeOn() noexcept
    {
        writeAt = (writeAt + 1) % std::max<int> (1, memory.pattern().length);
        page = writeAt / 8;
    }
    NotePatternMemory& memory;
};

NotePatternMemory makeFactoryPatterns();
} // namespace omega::grind
