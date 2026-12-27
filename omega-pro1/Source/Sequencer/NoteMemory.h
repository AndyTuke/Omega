#pragma once

#include <Sequencer/HeldKeys.h>

#include <algorithm>
#include <array>
#include <cstdint>

namespace omega::pro1
{
inline constexpr int notesPerBank = 64;
inline constexpr std::uint8_t restNote = 255;

// The sequencer's two banks: notes and rests, all as long as each other. Saved whole with the project.
struct NoteMemory
{
    std::uint32_t version = 1;
    std::array<std::array<std::uint8_t, notesPerBank>, 2> notes {};
    std::array<std::uint8_t, 2> length {};

    void clear (int bank) noexcept { length[(size_t) bank] = 0; }
    // As on the original, one note too many starts the bank again with that note.
    void add (int bank, std::uint8_t note) noexcept
    {
        auto& n = length[(size_t) bank];
        if (n >= notesPerBank)
            n = 0;
        if (n == 0 && note == restNote)
            return; // it cannot begin with a rest
        notes[(size_t) bank][n++] = note;
    }
    int count (int bank) const noexcept { return std::min<int> (length[(size_t) bank], notesPerBank); }
};

// As the original comes: a scale up in the first bank and down in the second.
inline NoteMemory startingNotes() noexcept
{
    constexpr int major[] = { 0, 2, 4, 5, 7, 9, 11 };
    NoteMemory m;
    for (int i = 0; i < 20; ++i)
    {
        m.add (0, (std::uint8_t) (48 + 12 * (i / 7) + major[i % 7]));
        m.add (1, (std::uint8_t) (48 + 12 * ((19 - i) / 7) + major[(19 - i) % 7]));
    }
    return m;
}

using omega::HeldKeys;
} // namespace omega::pro1
