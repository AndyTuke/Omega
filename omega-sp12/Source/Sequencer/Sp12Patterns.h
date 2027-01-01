#pragma once

#include "Sequencer/Sp12Memory.h"

namespace omega::sp12
{
// What a new one holds: segments of our own, 00 to 15, and a song that plays some of them.
inline Memory startingMemory() noexcept
{
    // A sound's line, a place for every sixteenth: x soft, X hard, - very soft.
    struct Line { int sound; const char* places; };
    struct Short { int bars, swing; Line lines[7]; };
    constexpr Short ours[] = {
        // 00 Corner Shop
        { 1, 1, { { bass1, "X......x.xx....." }, { snare1, "....X..-.-..X..-" }, { hihat1, "X.x.X.x.X.x.X.x." }, { hihat3, "..............x." } } },
        // 01 Corner Shop, answered
        { 1, 1, { { bass1, "X......x.xx..x.." }, { snare1, "....X..-.-..X.xX" }, { hihat1, "X.x.X.x.X.x.X..." }, { hihat3, "..............x." }, { cowbell, "..x...x..x......" } } },
        // 02 Long Shadow
        { 2, 2, { { bass2, "X..x......x.....X..x..x...x....." }, { snare2, "....X.......X.......X.......X..-" }, { hihat1, "xxX.xxX.xxX.xxX.xxX.xxX.xxX.xxX." }, { rim, "..........................x..x.." } } },
        // 03 Long Shadow, answered
        { 2, 2, { { bass2, "X..x......x.....X..x..x...x....." }, { snare2, "....X.......X.......X.......XxxX" }, { hihat1, "xxX.xxX.xxX.xxX.xxX.xxX.xxX....." }, { hihat3, "............................x..." }, { tom3, "..........................xx...." } } },
        // 04 Market Stall
        { 1, 3, { { bass1, "X.x....xX.x....." }, { claps1, "....X.......X..." }, { hihat1, "XxxxXxxxXxxxXxxx" }, { rim, "...x..x...x..x.." }, { elTom4, "..............x." } } },
        // 05 Market Stall, answered
        { 1, 3, { { bass1, "X.x....xX.x..x.." }, { claps1, "....X.......X.X." }, { hihat1, "XxxxXxxxXxxx...." }, { hihat3, "............x..." }, { rim, "...x..x...x..x.." } } },
        // 06 Steel Door
        { 1, 0, { { bass1, "X...X...X...X..." }, { elSnare1, "....X.......X..." }, { hihat3, "..X...X...X...X." }, { hihat1, "x..xx..xx..xx..x" }, { claps2, "....x.......x..x" } } },
        // 07 Steel Door, answered
        { 1, 0, { { bass1, "X...X...X...X.X." }, { elSnare1, "....X.......X..X" }, { elTom1, "........xx......" }, { elTom2, "..........xx...." }, { elTom3, "............xx.." }, { elTom4, "..............xx" } } },
        // 08 Low Ceiling
        { 2, 3, { { bass2, "X.....x...x.....X......x..x....." }, { snare1, "....X..-....X.-.....X..-....X..." }, { hihat2, "X...X...X...X...X...X...X...X..." }, { hihat1, "..x...x...x...x...x...x...x...x." } } },
        // 09 Six In The Morning
        { 1, 0, { { bass1, "X.........x....." }, { snare2, "........X......." }, { ride1, "X.x.X.x.X.x.X.x." }, { rim, "......x......x.." } } },
        // 10 Bell Tower
        { 1, 0, { { bass2, "X.....X...X....." }, { snare1, "....X.......X..." }, { cowbell, "X.xxX.x.X.xxX.x." }, { ride2, "X...x...X...x..." } } },
        // 11 Two Snares
        { 1, 1, { { bass1, "X..x..x...X..x.." }, { snare1, "....X.......X..." }, { elSnare2, "..........x....." }, { hihat1, "xxXxxxXxxxXxxxXx" } } },
        // 12 Down The Stairs
        { 1, 0, { { bass1, "X..............." }, { snare1, "X.xxX..........." }, { tom1, ".....xXx........" }, { tom2, "........XxX....." }, { tom3, "...........xXx.." }, { tom4, "..............XX" } } },
        // 13 Half Speed
        { 2, 0, { { bass2, "X.........x.....X.x...x........." }, { snare2, "........X...............X.....x." }, { hihat1, "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x." }, { crash, "X..............................." } } },
        // 14 Hands Only
        { 1, 2, { { claps1, "X..X..X...X.X..." }, { claps2, "....x..x....x..x" }, { rim, "x.x.x.x.x.x.x.x." } } },
        // 15 Last One
        { 1, 0, { { bass1, "X..............." }, { crash, "X..............." } } },
    };
    Memory m;
    int number = 0;
    for (const auto& o : ours)
    {
        auto& s = m.segments[(std::size_t) number];
        s.bars = (std::uint8_t) o.bars;
        s.swing = (std::uint8_t) o.swing;
        s.recorded = 1;
        s.measure();
        for (const auto& line : o.lines)
            for (int i = 0; line.places != nullptr && line.places[i] != 0; ++i)
                if (const char c = line.places[i]; c != '.')
                {
                    Hit h;
                    h.tick = (std::uint32_t) (ticksPerBeat / 4 * i);
                    h.sound = (std::uint8_t) line.sound;
                    h.velocity = c == 'X' ? 127 : c == 'x' ? 96 : 52;
                    m.write (number, h);
                }
        ++number;
    }
    auto& song = m.songs[0];
    song.tempo = 960;
    const auto add = [&song] (Step s) { song.steps[song.count++] = s; };
    for (const int answer : { 1, 3 })
    {
        add ({ Step::repeat });
        add ({ Step::segment, (std::int8_t) (answer - 1) });
        add ({ Step::endRepeat, 3 });
        add ({ Step::segment, (std::int8_t) answer });
    }
    add ({ Step::segment, 12 });
    add ({ Step::loop });
    return m;
}
} // namespace omega::sp12
