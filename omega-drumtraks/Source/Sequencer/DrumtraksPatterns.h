#pragma once

#include "Sequencer/DrumtraksMemory.h"

namespace omega::drumtraks
{
// What a new one holds: patterns of our own, 00 to 15, and a song that plays some of them.
inline Memory startingMemory() noexcept
{
    // A drum's line, a place for every sixteenth: x a hit, X an accented one.
    struct Line { int drum; const char* places; };
    struct Short { int measures, swing; Line lines[8]; };
    constexpr Short ours[] = {
        // 00 Front Room
        { 1, 0, { { bass, "X......x..x....." }, { snare, "....X.......X..." }, { closedHat, "x.x.x.x.x.x.x..." }, { openHat, "..............x." }, { cowbell, "..x..x....x..x.." } } },
        // 01 Front Room, answered
        { 1, 0, { { bass, "X......x..x..x.." }, { snare, "....X.......X..x" }, { closedHat, "x.x.x.x.x.x.x.x." }, { cowbell, "..x..x....x..x.." }, { tom1, "..........x....." }, { tom2, "...........xx..." } } },
        // 02 Streetlight
        { 1, 0, { { bass, "X..x....X.x....." }, { claps, "....X.......X..." }, { closedHat, "xxxxxxxxxxxxxxxx" }, { rim, "...x..x....x..x." } } },
        // 03 Streetlight, answered
        { 1, 0, { { bass, "X..x....X.x...x." }, { claps, "....X.......X.xx" }, { closedHat, "xxxxxxxxxxxxx..." }, { openHat, ".............x.." }, { rim, "...x..x....x..x." } } },
        // 04 Long Corridor
        { 1, 0, { { bass, "X...x...x...x..." }, { snare, "....X.......X..." }, { closedHat, "x...x...x...x..." }, { openHat, "..x...x...x...x." }, { cabasa, "xxxxxxxxxxxxxxxx" } } },
        // 05 Long Corridor, answered
        { 1, 0, { { bass, "X...x...x...x..." }, { snare, "....X.......XxxX" }, { closedHat, "x...x...x......." }, { openHat, "..x...x...x....." }, { cabasa, "xxxxxxxxxxxx...." } } },
        // 06 Rubber Gloves
        { 2, 3, { { bass, "X.....x...x.....X..x..x...x....." }, { snare, "....X.......X.......X.......X..." }, { closedHat, "x.xxx.xxx.xxx.xxx.xxx.xxx.xxx.x." }, { openHat, "...............................x" },
                  { tambourine, "....x.......x.......x.......x..." } } },
        // 07 Tin Roof
        { 1, 2, { { bass, "X.x....x..x....." }, { snare, "....X..x.x..X..." }, { closedHat, "x.x.x.x.x.x.x.x." }, { ride, "x...x...x...x..." } } },
        // 08 Half Past Two
        { 2, 0, { { bass, "X.........x.....X.....x........." }, { snare, "........X...............X......." }, { closedHat, "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x..." }, { openHat, "..............................x." },
                  { rim, "......x......x........x......x.." } } },
        // 09 Six Toms
        { 1, 0, { { bass, "X.....x.X......." }, { tom1, "..X..x....X..x.." }, { tom2, "...x...xx..x..xx" }, { closedHat, "x...x...x...x..." }, { claps, "............X..." } } },
        // 10 Market Square
        { 1, 0, { { bass, "X..x..x.X..x..x." }, { cowbell, "X.x.xx.xX.xx.x.x" }, { cabasa, "x.xxx.xxx.xxx.xx" }, { rim, "...x..x...x..x.." }, { tom2, "..............x." } } },
        // 11 Night Bus
        { 1, 1, { { bass, "X..X..x...x..x.." }, { snare, "....X..x....X..." }, { closedHat, "xxXxxxXxxxXxxxXx" }, { tambourine, "..x...x...x...x." } } },
        // 12 Paper Walls
        { 1, 0, { { bass, "X...X...X...X..." }, { claps, "....X.......X..." }, { openHat, "..X...X...X...X." }, { closedHat, "xx.xxx.xxx.xxx.x" }, { cowbell, "...x......x....." } } },
        // 13 Roll Down
        { 1, 0, { { snare, "x.x.xxxxXxXxXXXX" }, { bass, "X...x...x...x..." } } },
        // 14 Tom Fall
        { 1, 0, { { bass, "X......x........" }, { tom1, "....XxXx........" }, { tom2, "........XxXxXx.." }, { claps, "..............XX" } } },
        // 15 Last One
        { 1, 0, { { bass, "X..............." }, { crash, "X..............." } } },
    };
    Memory m;
    int number = 0;
    for (const auto& o : ours)
    {
        auto& p = m.patterns[(size_t) number];
        p.measures = (std::uint8_t) o.measures;
        p.swing = (std::uint8_t) o.swing;
        p.measure();
        for (const auto& line : o.lines)
            for (int i = 0; line.places != nullptr && line.places[i] != 0; ++i)
                if (line.places[i] != '.')
                {
                    Hit h;
                    h.tick = (std::uint32_t) (6 * i);
                    h.drum = (std::uint8_t) line.drum;
                    h.flags = line.places[i] == 'X' ? Hit::accented : 0;
                    m.write (number, h);
                }
        ++number;
    }
    for (const int p : { 0, 0, 0, 1, 2, 2, 2, 3, 0, 0, 0, 14 })
        m.songs[0].steps[m.songs[0].count++] = Step::ofPattern (p);
    return m;
}
} // namespace omega::drumtraks
