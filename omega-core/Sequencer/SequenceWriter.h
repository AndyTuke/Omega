#pragma once

#include <Sequencer/MotionMemory.h>
#include <Sequencer/NoteText.h>

#include <initializer_list>

namespace omega
{
// Writes an instrument's own sequences, one after another, each starting as a copy of the one before.
class SequenceWriter
{
public:
    SequenceWriter (DrumSequencer& s, StepNotes& n, MotionMemory& m) : steps (s), notes (n), memory (m)
    {
        for (int i = 0; i < notes.numPatterns(); ++i)
        {
            steps.setPattern (i, {});
            for (int l = 0; l < notes.numLines(); ++l)
                notes.clear (i, l);
        }
        memory.clearAll();
    }
    SequenceWriter& length (int count) { steps.setLength (now, count); return *this; }
    SequenceWriter& line (int which, std::string_view text) { writeNotes (steps, notes, now, which, text); return *this; }
    // From one step on, a knob's places in hundredths of its travel; -1 leaves it alone on a step.
    SequenceWriter& move (int knob, int from, std::initializer_list<int> places)
    {
        for (const int v : places)
        {
            if (v >= 0)
                memory.setMove (now, 0, knob, from, motionOf (0.01f * (float) v));
            ++from;
        }
        return *this;
    }
    // From one place to another, evenly over so many steps; endLane is where a knob that glides ends each step, or -1.
    SequenceWriter& sweep (int knob, int endLane, int from, int count, int start, int finish)
    {
        for (int i = 0; i < count; ++i)
        {
            const auto at = [&] (int n) { return motionOf (0.01f * ((float) start + (float) (finish - start) * (float) n / (float) count)); };
            memory.setMove (now, 0, knob, from + i, at (i));
            if (endLane >= 0)
                memory.setMove (now, 0, endLane, from + i, at (i + 1));
        }
        return *this;
    }
    SequenceWriter& skip (std::initializer_list<int> which) { for (const int s : which) steps.setSkipped (now, s, true); return *this; }
    SequenceWriter& next()
    {
        steps.setPattern (now + 1, steps.pattern (now));
        notes.copy (now, now + 1);
        memory.copy (now, now + 1);
        ++now;
        return *this;
    }

private:
    DrumSequencer& steps;
    StepNotes& notes;
    MotionMemory& memory;
    int now = 0;
};
} // namespace omega
