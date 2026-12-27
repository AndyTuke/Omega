#pragma once

#include "Audio/Rs9Params.h"

#include <Sequencer/DesignerBeats.h>

#include <array>
#include <cstdint>

namespace omega::rs9
{
// One track's steps: x a hit, X one with an accent, ? one by chance, f a flam.
struct TrackLine { int track; const char* steps; int length = 0; };

// levels: what CV OUT does, 0 to 9 on a step, or a dash for no change.
template <std::size_t N>
constexpr DrumPattern trackBeat (int length, int stepsPerQuarter, const TrackLine (&lines)[N], const char* levels = "")
{
    DrumPattern p;
    p.length = length;
    p.stepsPerQuarter = stepsPerQuarter;
    for (const auto& line : lines)
    {
        const auto t = (std::size_t) (line.track - 1);
        p.lengths[t] = line.length;
        for (int i = 0; line.steps[i] != 0; ++i)
        {
            const char c = line.steps[i];
            const auto bit = std::uint64_t { 1 } << i;
            if (c == '.')
                continue;
            p.hits[t] |= bit;
            if (c == 'X') p.soft[t] |= bit; // this machine's other strength is the accented one
            if (c == '?') p.maybe[t] |= bit;
            if (c == 'f') p.flam[t] |= bit;
        }
    }
    for (int i = 0; levels[i] != 0; ++i)
        if (levels[i] != '-')
            p.levels[(std::size_t) i] = DrumPattern::levelOf ((float) (levels[i] - '0') / 9.0f);
    return p;
}

// Our own, on tracks that send the usual drum notes until MAP changes them: 1 bass drum, 2 snare, 3 to 5 toms, 6 rim, 7 clap,
// 8 closed hat, 9 open hat, 10 crash. The last four are the fills.
inline constexpr std::array<DrumBeat, 16> beats {{
    { "Four To Go", trackBeat (16, 4, { { 1, "X...x...X...x..." }, { 7, "....X.......X..." }, { 8, "x.x.x.x.x.x.x.xx" }, { 9, "..X...x...X...x." } }) },
    { "Two Voices", trackBeat (16, 4, { { 1, "X..x..x.X..x..x." }, { 2, "..x..x....x..x.x" } }, "2-4-6-8-9-7-5-3-") },
    { "Four Toms", trackBeat (32, 4, { { 1, "X.......x..x....X.......x..x...." }, { 2, "...x..x.......x....x..x.......x." }, { 3, "....X.....x.....x...X.....x....." }, { 4, ".x.....x....X....x.....x....X.xx" } }) },
    { "Disco Fall", trackBeat (16, 4, { { 1, "x...x...x...x..." }, { 2, "....X.......X..." }, { 3, "..............X." }, { 8, "x.X.x.X.x.X.x.X." }, { 9, "..x...x...x...x." } }) },
    { "Electro Corner", trackBeat (32, 4, { { 1, "X.....x...x.....X..x..x...x....." }, { 2, "....X.......X.......X.......X..x" }, { 6, "..x..x....x..x....x..x....x..x.." }, { 8, "x.xxx.xxx.xxx.xxx.xxx.xxx.xxx.xx" } }) },
    { "Half Time", trackBeat (32, 4, { { 1, "X.........x...x.....x..x........" }, { 2, "........X...............X......." }, { 8, "x.x.xxx.x.x.x.x.x.x.xxx.x.x.x?x?" }, { 5, "............................x..." }, { 4, "..............................x." } }) },
    { "Threes And Fours", trackBeat (16, 4, { { 1, "X...x...x...x..." }, { 2, "X..", 3 }, { 3, "X....", 5 }, { 6, "x..x..x", 7 }, { 8, "x.x.x.x.x.x.x.x." } }) },
    { "Dice Box", trackBeat (16, 4, { { 1, "X..?..x.X.?...x." }, { 2, "....X..?.?..X..?" }, { 3, "?..?..?..?..?..?" }, { 4, ".?..?..?..?..?.." }, { 8, "x?x?x?x?x?x?x?x?" } }) },
    { "Swung Sixes", trackBeat (24, 6, { { 1, "X.....x..x..X.....x....." }, { 2, "......X...........X....x" }, { 8, "x..x.xx..x.xx..x.xx..x.x" } }) },
    { "Slow Waltz", trackBeat (12, 4, { { 1, "X.....x....." }, { 2, "....x...X..." }, { 8, "x.x.x.x.x.xx" }, { 10, "X..........." } }) },
    { "Broken Up", trackBeat (32, 4, { { 1, "X.x.......xx....X.x.......x..x.." }, { 2, "....X..x.x..X..x....X..x.x....Xf" }, { 8, "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x." } }) },
    { "Slow Sweep", trackBeat (16, 4, { { 1, "X...x...x...x..." }, { 2, "x.xxx.xxx.xxx.xx" }, { 8, "..x...x...x...x." } }, "0112233445566789") },
    { "Fill, Ladder", trackBeat (16, 4, { { 1, "X...x...x...x..." }, { 5, "X.xx............" }, { 4, "....X.xx........" }, { 3, "........X.xx...." }, { 2, "............XXXX" } }) },
    { "Fill, Snare", trackBeat (16, 4, { { 1, "X...x...x...x..." }, { 2, "x..x..x.x.x.XXXX" } }) },
    { "Fill, Claps", trackBeat (16, 4, { { 1, "X...x...x...x..." }, { 7, "X..X..X..X..X.XX" }, { 9, "..x...x...x...x." } }) },
    { "Fill, Drop", trackBeat (16, 4, { { 1, "X..............." }, { 10, "X..............." }, { 2, "............f.XX" } }) },
}};

inline DrumPattern startingPattern (int index) noexcept
{
    return index < (int) beats.size() ? beats[(std::size_t) index].pattern : DrumPattern();
}

// RAND: new steps for one track. A track means nothing by itself here, so the first is thick on the beat and the rest thin out.
inline void randomiseTrack (DrumSequencer& s, int pattern, int track, std::uint32_t& dice) noexcept
{
    const auto p = s.pattern (pattern);
    const int length = p.lengths[(std::size_t) track] > 0 ? p.lengths[(std::size_t) track] : p.length;
    const auto chance = [&dice] (int percent) { return (int) (nextRandom (dice) % 100) < percent; };
    for (int step = 0; step < length; ++step)
    {
        const bool onBeat = step % p.stepsPerQuarter == 0;
        const int percent = track == 0 ? (step == 0 ? 100 : onBeat ? 80 : 12) : onBeat ? 35 : 22;
        const bool on = chance (percent);
        s.setHit (pattern, track, step, on, on && chance (30));
    }
}
} // namespace omega::rs9
