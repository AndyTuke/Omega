#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace omega::oxione
{
// What was read from a MIDI file: up to eight bars of notes, in order. It never changes once a pattern holds it.
struct Clip
{
    static constexpr int ticksPerBeat = 24, beatsPerBar = 4, mostBars = 8, mostNotes = 1280, mostAtOnce = 7;
    struct Note { std::uint16_t at = 0, length = 1; std::uint8_t note = 60, velocity = 100; };

    std::vector<Note> notes;
    int bars = 1;
    std::string name;

    int ticks() const noexcept { return bars * beatsPerBar * ticksPerBeat; }
    double timeOf (std::int64_t count) const noexcept // in beats, of the note it comes to after count others
    {
        const auto all = (std::int64_t) notes.size();
        return (double) (count / all * ticks() + notes[(size_t) (count % all)].at) / ticksPerBeat;
    }
};
} // namespace omega::oxione
