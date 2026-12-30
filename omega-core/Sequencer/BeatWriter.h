#pragma once

#include <Sequencer/DrumSequencer.h>
#include <Sequencer/MotionMemory.h>

#include <initializer_list>
#include <string>
#include <string_view>

namespace omega
{
// Writes the sequences of a preset with recorded knobs, as rows of text: one sequence after another, each starting as a copy of
// the one before. Everything there was goes.
class BeatWriter
{
public:
    BeatWriter (DrumSequencer& s, MotionMemory& m, int count) : sequencer (s), memory (m)
    {
        for (int i = 0; i < count; ++i)
            sequencer.setPattern (i, {});
        memory.clearAll();
    }

    BeatWriter& length (int steps)
    {
        sequencer.setLength (now, steps);
        return *this;
    }
    // Steps, x for a hit; a row shorter than the sequence goes round until it is full.
    BeatWriter& row (int part, std::string_view steps)
    {
        auto p = sequencer.pattern (now);
        p.hits[(std::size_t) part] = drumRow (filled (steps).c_str());
        sequencer.setPattern (now, p);
        return *this;
    }
    // The steps a part leaves out by itself, x for each.
    BeatWriter& leaveOut (int part, std::string_view steps)
    {
        auto p = sequencer.pattern (now);
        p.leftOut[(std::size_t) part] = drumRow (filled (steps).c_str());
        sequencer.setPattern (now, p);
        return *this;
    }
    // From one step on, a knob's places in hundredths of its travel; -1 leaves it alone on a step.
    BeatWriter& move (int voice, int knob, int from, std::initializer_list<int> values)
    {
        for (const int v : values)
        {
            if (v >= 0)
                memory.setMove (now, voice, knob, from, motionOf (0.01f * (float) v));
            ++from;
        }
        return *this;
    }
    // The same for a whole row, which goes round like a row of steps: a sign is so many times `each` above `start`, 0 to 9 and
    // then a to z; anything else leaves the knob alone.
    BeatWriter& places (int voice, int knob, float start, float each, std::string_view steps)
    {
        const auto text = filled (steps);
        for (int i = 0; i < (int) text.size(); ++i)
        {
            const char c = text[(std::size_t) i];
            const int times = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'z' ? 10 + c - 'a' : -1;
            if (times >= 0)
                memory.setMove (now, voice, knob, i, motionOf (start + each * (float) times));
        }
        return *this;
    }
    BeatWriter& ninths (int voice, int knob, std::string_view steps) { return places (voice, knob, 0.0f, 1.0f / 9.0f, steps); } // of its travel, 0 to 9
    BeatWriter& next()
    {
        sequencer.setPattern (now + 1, sequencer.pattern (now));
        memory.copy (now, now + 1);
        ++now;
        return *this;
    }

private:
    std::string filled (std::string_view steps) const
    {
        std::string text;
        while ((int) text.size() < sequencer.lengthOf (now))
            text += steps;
        text.resize ((std::size_t) sequencer.lengthOf (now));
        return text;
    }

    DrumSequencer& sequencer;
    MotionMemory& memory;
    int now = 0;
};
} // namespace omega
