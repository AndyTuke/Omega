#pragma once

#include "Sequencer/Mc202Memory.h"
#include "Sequencer/Mc202Player.h"
#include "Sequencer/Mc202Recorder.h"

#include <array>
#include <cstdint>

namespace omega::mc202
{
// Every key on the front. The first 32 are the little keyboard, from its lowest F.
enum Key
{
    numNoteKeys = 32,
    keyShift = numNoteKeys, keyDown, keyNorm, keyUp, keyChannel, keyPlay, keyEdit, keyTempo,
    keyStepBack, keyStepFwd, keyMeasBack, keyMeasFwd, keyContStop, keyStart, keyBar, keyEnter, keyTapPorta, keyTapAccent,
    numKeys
};
enum class Mode { play, pitch, step, gate };

// What the display says: five places, and the marks at its sides. A '^' is the bar that means sharp, '_' flat.
struct Display5
{
    std::array<char, 5> text { '1', '-', '-', '-', '-' };
    Mode mode = Mode::play;
    bool cycle = false, slides = false, accented = false, shifted = false;
};

// The keys and what they do: entering and changing the two channels' notes as the original's manual tells it. It works on a
// memory it is handed, and says through Answer what the engine is to do. No clock, no sound, no JUCE.
class Mc202Composer
{
public:
    struct Answer
    {
        enum class Does { nothing, start, contStop, record } does = Does::nothing;
        int sounds = -1; // a pitch to sound for as long as the key is down
        bool changed = false;
    };

    // shifted: pressed together with SHIFT (the right button).
    Answer press (Key, bool shifted, Memory&, const Mc202Player&, Mc202Recorder&, bool playing) noexcept;
    void release (Key) noexcept;
    // A note from the little keyboard, MIDI or the sockets. True if it was written.
    bool note (int pitch, Memory&) noexcept;
    Display5 display (const Memory&, const Mc202Player&, const Mc202Recorder&, bool playing, int tempo) const noexcept;

    int channel() const noexcept { return chosen; }
    int cursor() const noexcept { return place[(size_t) chosen]; }
    void setCursor (int to) noexcept { place[(size_t) chosen] = std::max (0, to); }
    Mode mode() const noexcept { return now; }
    int beatsInBar() const noexcept { return beats; }
    Mc202Recorder::Kind armedFor() const noexcept { return task == Task::tapping ? Mc202Recorder::Kind::tapping : Mc202Recorder::Kind::playing; }
    // The notes were replaced: back to their beginning.
    void rewind() noexcept { place = {}; task = Task::none; forgetEntry(); }

private:
    enum class Task { none, deleteNote, deleteMeasure, copyMeasure, insertNotes, realTime, tapping, goToMeasure };
    enum class Word { none, tempo, accent, sign, room, measureTicks, measure, blank };

    void forgetEntry() noexcept { typed = -1; gateChosen = false; pendingStep = -1; }
    void endShift() noexcept { latched = false; }
    Answer shiftedKey (Key, Memory&, bool playing) noexcept;
    Answer enter (Memory&, bool dotted) noexcept;
    Answer noteKey (int key, Memory&) noexcept;
    Answer moveBy (int notes, const Memory&) noexcept;
    Answer moveByMeasure (int measures, const Memory&) noexcept;
    Answer hear (const Memory&) const noexcept;
    int shownNote (const Memory&) const noexcept;

    Mode now = Mode::play;
    Task task = Task::none;
    Word word = Word::none;
    std::array<int, numChannels> place {}; // where each channel is being written: the note the next key goes to
    int chosen = 0, octave = 0, beats = 4, typed = -1, pendingStep = -1, gateKey = 2, copied = 1, checked = 1;
    bool latched = false, gateChosen = false;
    Key heldWord = numKeys;
};
} // namespace omega::mc202
