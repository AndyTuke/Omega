#pragma once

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
                if (word[i] < 'A' || word[i] > 'G')
                    continue;
                static constexpr int ofLetter[7] = { 9, 11, 0, 2, 4, 5, 7 };
                int semitone = ofLetter[word[i] - 'A'];
                std::size_t digit = i + 1;
                if (digit < word.size() && (word[digit] == '#' || word[digit] == 'b'))
                    semitone += word[digit++] == '#' ? 1 : -1;
                if (digit >= word.size() || word[digit] < '0' || word[digit] > '9')
                    continue;
                StepNote n;
                n.note = 12 * (word[digit] - '0' + 1) + semitone;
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
