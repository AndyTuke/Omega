#pragma once

#include <Sequencer/DrumSteps.h>

#include <cstddef>

// How the starting patterns of Behringer's bigger analogue drum machines (the RD-8, the RD-9) are written down.
namespace omega
{
inline constexpr int firstDesignerFill = 12; // of each sixteen patterns the last four are the fills

struct DrumBeat
{
    const char* name;
    DrumPattern pattern;
};

// One drum's steps, an x each: always, only by chance, and as a flam.
struct DrumLine { int voice; const char* steps; const char* maybe = ""; const char* flam = ""; };

template <std::size_t N>
constexpr DrumPattern drumBeat (int length, int stepsPerQuarter, const DrumLine (&lines)[N])
{
    DrumPattern p;
    p.length = length;
    p.stepsPerQuarter = stepsPerQuarter;
    for (const auto& line : lines)
    {
        const auto v = (std::size_t) line.voice;
        p.maybe[v] = drumRow (line.maybe);
        p.flam[v] = drumRow (line.flam);
        p.hits[v] = drumRow (line.steps) | p.maybe[v] | p.flam[v];
    }
    return p;
}
} // namespace omega
