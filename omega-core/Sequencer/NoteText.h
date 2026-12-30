#pragma once

#include <Sequencer/NoteName.h>
#include <Sequencer/StepNotes.h>

#include <string_view>

namespace omega
{
// Writes a line of a pattern from text, for an instrument's own presets: a step for every word. "A1" is a note (C4 is middle C),
// "C2+E2+G2" several at once, "." a rest, "-" goes on with the note before it. After a note: "~" slides into the next step's,
// "!" accents it, "'" is short. A line with fewer words than the pattern has steps goes round until it is full.
inline void writeNotes (DrumSequencer& steps, StepNotes& notes, int pattern, int line, std::string_view text) noexcept
{
    notes.clear (pattern, line);
    const int length = steps.lengthOf (pattern);
    std::size_t at = 0;
    int last = -1;
    for (int step = 0; step < length;)
    {
        while (at < text.size() && text[at] == ' ')
            ++at;
        if (at >= text.size())
        {
            if (step == 0)
                return;
            at = 0;
            continue;
        }
        const auto end = std::min (text.find (' ', at), text.size());
        const auto word = text.substr (at, end - at);
        at = end;

        bool isNote = false;
        if (word == "-" && last >= 0)
        {
            for (int i = 0; i < notes.notesPerStep(); ++i)
                if (auto n = notes.note (pattern, line, last, i); n.isThere())
                {
                    n.length = std::min (n.length + StepNote::partsOfStep, StepNote::longest);
                    notes.setNote (pattern, line, last, n, i);
                }
        }
        else
        {
            bool slide = false, accent = false, isShort = false;
            for (const char c : word)
            {
                slide = slide || c == '~';
                accent = accent || c == '!';
                isShort = isShort || c == '\'';
            }
            for (std::size_t i = 0; i < word.size(); ++i)
            {
                const int note = noteIn (word, i);
                if (note < 0)
                    continue;
                --i;
                StepNote n;
                n.note = note;
                n.velocity = 100;
                n.length = isShort ? StepNote::partsOfStep / 4 : StepNote::partsOfStep * 3 / 4;
                n.slide = slide;
                n.accent = accent;
                notes.add (pattern, line, step, n);
                isNote = true;
            }
            last = isNote ? step : -1;
        }
        steps.setHit (pattern, line, step, isNote);
        ++step;
    }
}
} // namespace omega
