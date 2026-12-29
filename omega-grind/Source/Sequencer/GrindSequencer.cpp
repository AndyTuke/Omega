#include "Sequencer/GrindSequencer.h"

#include <initializer_list>

namespace omega::grind
{
// The first bank holds eight patterns to play with, which the presets use; every other one is a flat line of eight notes.
NotePatternMemory makeFactoryPatterns()
{
    NotePatternMemory memory;
    enum : std::uint8_t { x = 0 }; // a rest
    struct Note { int note, gate = 4, ratchet = 1; bool accent = false, glide = false; };
    const auto put = [&memory] (int at, std::initializer_list<Note> notes)
    {
        auto& p = memory.patterns[(size_t) at];
        p.length = (std::uint8_t) notes.size();
        size_t i = 0;
        for (const auto& n : notes)
        {
            auto& s = p.steps[i++];
            s.note = (std::uint8_t) (n.note == x ? 36 : n.note);
            s.rest = n.note == x ? 1 : 0;
            s.gateLength = (std::uint8_t) n.gate;
            s.ratchet = (std::uint8_t) n.ratchet;
            s.accent = n.accent ? 1 : 0;
            s.glide = n.glide ? 1 : 0;
        }
    };
    // A bass line, a slow one, an arpeggio, a riff, a kick, a backbeat, hats, and a melody.
    put (0, { { 36, 4, 1, true }, { x }, { 36 }, { 48, 2 }, { 36 }, { 39, 4, 1, false, true }, { x }, { 43, 4, 1, true }, { 36 }, { x }, { 36 }, { 46, 2 }, { 34, 8 }, { 34 }, { 41, 4, 1, false, true }, { 43, 4, 2 } });
    put (1, { { 48, 8 }, { 48, 8 }, { 48, 6 }, { x }, { 51, 8 }, { 51, 8 }, { 51, 6 }, { x }, { 55, 8 }, { 55, 8 }, { 55, 6 }, { x }, { 53, 8 }, { 53, 8 }, { 50, 8 }, { 50, 6 } });
    put (2, { { 48 }, { 55 }, { 60 }, { 63 }, { 67 }, { 63 }, { 60 }, { 55 }, { 46 }, { 53 }, { 58 }, { 62 }, { 65 }, { 62 }, { 58 }, { 53 } });
    put (3, { { 36, 6, 1, true }, { 36, 2 }, { x }, { 36 }, { x }, { 48, 2, 1, true }, { 36 }, { x }, { 39, 6, 1, true }, { 39, 2 }, { x }, { 41 }, { x }, { 43, 2, 1, true }, { 46, 6, 1, false, true }, { 48, 2 } });
    put (4, { { 36, 4, 1, true }, { x }, { x }, { x }, { 36 }, { x }, { x }, { 36, 2 }, { 36, 4, 1, true }, { x }, { x }, { x }, { 36 }, { x }, { 36, 2 }, { x } });
    put (5, { { x }, { x }, { x }, { x }, { 48, 4, 1, true }, { x }, { x }, { 48, 2 }, { x }, { x }, { x }, { x }, { 48, 4, 1, true }, { x }, { x }, { 48, 2, 3 } });
    put (6, { { 72, 2 }, { 72, 1 }, { 72, 4, 1, true }, { 72, 1 }, { 72, 2 }, { 72, 1 }, { 72, 4, 1, true }, { 72, 2, 2 } });
    put (7, { { 60, 8 }, { 60 }, { 63 }, { 67, 8 }, { 67 }, { 65 }, { 63 }, { 58 }, { 60, 8 }, { 60, 8 }, { 60 }, { x }, { 55 }, { 58 }, { 63, 4, 1, false, true }, { 62 } });
    return memory;
}
} // namespace omega::grind
