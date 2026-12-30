#pragma once

#include "Sequencer/OxiOnePattern.h"

#include <algorithm>
#include <array>

namespace omega::oxione
{
// A kind of chord, up from its root: by degrees of the scale, so that it always belongs to it, or by semitones, whatever the
// scale. Our own list; the panel shows sixteen at a time.
struct ChordType { const char* name; bool inScale; int count; std::array<int, 6> up; };
inline constexpr std::array chordTypes
{
    ChordType { "Triad", true, 3, { 0, 2, 4 } },           ChordType { "7th",   true, 4, { 0, 2, 4, 6 } },        ChordType { "9th",   true, 5, { 0, 2, 4, 6, 8 } },   ChordType { "11th",  true, 6, { 0, 2, 4, 6, 8, 10 } },
    ChordType { "6th",   true, 4, { 0, 2, 4, 5 } },        ChordType { "6/9",   true, 5, { 0, 2, 4, 5, 8 } },     ChordType { "add9",  true, 4, { 0, 2, 4, 8 } },      ChordType { "add11", true, 4, { 0, 2, 4, 10 } },
    ChordType { "sus2",  true, 3, { 0, 1, 4 } },           ChordType { "sus4",  true, 3, { 0, 3, 4 } },           ChordType { "7sus2", true, 4, { 0, 1, 4, 6 } },      ChordType { "7sus4", true, 4, { 0, 3, 4, 6 } },
    ChordType { "5th",   true, 2, { 0, 4 } },              ChordType { "3rd",   true, 2, { 0, 2 } },              ChordType { "4ths",  true, 3, { 0, 3, 6 } },         ChordType { "13th",  true, 5, { 0, 2, 4, 6, 12 } },
    ChordType { "maj",   false, 3, { 0, 4, 7 } },          ChordType { "min",   false, 3, { 0, 3, 7 } },          ChordType { "dim",   false, 3, { 0, 3, 6 } },        ChordType { "aug",   false, 3, { 0, 4, 8 } },
    ChordType { "dom7",  false, 4, { 0, 4, 7, 10 } },      ChordType { "maj7",  false, 4, { 0, 4, 7, 11 } },      ChordType { "min7",  false, 4, { 0, 3, 7, 10 } },    ChordType { "m7b5",  false, 4, { 0, 3, 6, 10 } },
    ChordType { "dim7",  false, 4, { 0, 3, 6, 9 } },       ChordType { "mMaj7", false, 4, { 0, 3, 7, 11 } },      ChordType { "7b5",   false, 4, { 0, 4, 6, 10 } },    ChordType { "7#5",   false, 4, { 0, 4, 8, 10 } },
    ChordType { "7b9",   false, 5, { 0, 4, 7, 10, 13 } },  ChordType { "7#9",   false, 5, { 0, 4, 7, 10, 15 } },  ChordType { "maj9",  false, 5, { 0, 4, 7, 11, 14 } }, ChordType { "min9",  false, 5, { 0, 3, 7, 10, 14 } },
};
inline constexpr int numChordTypes = (int) chordTypes.size(), chordBank = 16;
static_assert (numChordTypes == Chord::numTypes);
inline constexpr const char* voicingNames[Chord::numVoicings] = { "None", "Inv 1", "Inv 2", "Open", "Open1", "Open2", "Auto" };

// The notes of a chord on this root, from the lowest up; at most eight, each once.
inline std::uint64_t notesOf (const Chord& chord, int root, const ScaleOnRoot& scale, bool withBass) noexcept
{
    const auto& type = chordTypes[(size_t) chord.type];
    std::array<int, 16> notes {};
    int count = 0;
    for (int i = 0; i < type.count; ++i)
        notes[(size_t) count++] = type.inScale ? scale.moved (root, type.up[(size_t) i]) : root + type.up[(size_t) i];
    const auto sort = [&] { std::sort (notes.begin(), notes.begin() + count); };
    const auto invert = [&] (int times) { for (; times > 0; --times) { notes[0] += 12; sort(); } };
    switch (chord.voicing)
    {
        case Chord::first:  invert (1); break;
        case Chord::second: invert (2); break;
        case Chord::open: case Chord::open1: case Chord::open2:
            invert (chord.voicing - Chord::open);
            for (int i = 1; i < count; i += 2) // every other note an octave up
                notes[(size_t) i] += 12;
            sort();
            break;
        case Chord::automatic: // the turn whose middle lies nearest to that of the scale's own chord, so that one leads to the next
        {
            const int centre = (scale.note (scale.degree (root) / scale.degrees() * scale.degrees()) + 6) * count;
            for (int i = 0; i < 2 * count; ++i)
            {
                int sum = 0;
                for (int k = 0; k < count; ++k)
                    sum += notes[(size_t) k];
                if (sum - centre >= 6 && notes[(size_t) count - 1] >= 12)
                {
                    notes[(size_t) count - 1] -= 12;
                    sort();
                }
            }
            break;
        }
        default: break;
    }
    const int own = count;
    for (int i = 0; i < chord.spread && count < 12; ++i) // its lowest notes again, an octave or two above
        notes[(size_t) count++] = notes[(size_t) (i % own)] + 12 * (1 + i / own);
    std::uint64_t out = 0;
    if (withBass)
        out = Notes::with (out, std::clamp (root - 12, 0, 127), 8);
    sort();
    for (int i = 0; i < count && Notes::count (out) < 8; ++i)
        if (notes[(size_t) i] >= 0 && notes[(size_t) i] <= 127 && ! Notes::has (out, notes[(size_t) i]))
            out = Notes::with (out, notes[(size_t) i], 8);
    return out;
}
} // namespace omega::oxione
