#pragma once

#include "Audio/LmDrumParams.h"

#include <Sequencer/DrumSequencer.h>

#include <array>
#include <cstdint>

namespace omega::lmdrum
{
static_assert (numVoices <= DrumPattern::maxVoices);

// The machine has two strengths of hit. A soft one is half velocity, the original's -12 dB; a drum played by hand is
// recorded as soft when it is nearer that than a full hit.
enum class Loudness { off, soft, loud };
inline constexpr float softVelocity = 0.5f, softBelow = 0.75f;

// Drums that share a counter cut each other off, so only one of them can be on a step.
constexpr std::uint32_t sharingACounterWith (int voice) noexcept
{
    constexpr std::uint32_t groups[] = { 1u << snare | 1u << sidestick, 1u << closedHat | 1u << openHat,
                                         1u << hiTom | 1u << midTom | 1u << loTom | 1u << hiConga | 1u << loConga };
    for (const auto g : groups)
        if ((g >> voice & 1u) != 0)
            return g & ~(1u << voice);
    return 0;
}

// ---- The panel's step keys, and recording. Any thread.

inline Loudness stepOf (const DrumPattern& p, int voice, int step) noexcept
{
    const auto v = (std::size_t) voice;
    return (p.hits[v] >> step & 1) == 0 ? Loudness::off : (p.soft[v] >> step & 1) != 0 ? Loudness::soft : Loudness::loud;
}

inline void setStep (DrumSequencer& s, int pattern, int voice, int step, Loudness loudness) noexcept
{
    if (loudness != Loudness::off)
        for (int other = 0; other < numVoices; ++other)
            if ((sharingACounterWith (voice) >> other & 1u) != 0)
                s.setHit (pattern, other, step, false);
    s.setHit (pattern, voice, step, loudness != Loudness::off, loudness == Loudness::soft);
}

// ---- What a new instrument starts with: our own beats, one style each, then empty patterns.

struct Beat
{
    const char* name;
    DrumPattern pattern;
};

namespace detail
{
struct Line { Voice voice; const char* steps; }; // X a full hit, o a soft one

template <std::size_t N>
constexpr DrumPattern beat (int length, int stepsPerQuarter, const Line (&lines)[N])
{
    DrumPattern p;
    p.length = length;
    p.stepsPerQuarter = stepsPerQuarter;
    for (const auto& line : lines)
        for (int i = 0; line.steps[i] != 0; ++i)
            if (line.steps[i] == 'X' || line.steps[i] == 'o')
            {
                p.hits[(std::size_t) line.voice] |= std::uint64_t { 1 } << i;
                if (line.steps[i] == 'o')
                    p.soft[(std::size_t) line.voice] |= std::uint64_t { 1 } << i;
            }
    return p;
}
} // namespace detail

inline constexpr std::array<Beat, 16> beats {{
    { "Studio Pop", detail::beat (32, 4, {
        { bass,       "X.....X.X.......X.....X.X..X...." },
        { snare,      "....X.......X.......X.......X..o" },
        { closedHat,  "X.o.X.o.X.o.X.o.X.o.X.o.X.o.X..." },
        { openHat,    "..............................X." },
        { cabasa,     "o.X.o.X.o.X.o.X.o.X.o.X.o.X.o.X." } }) },
    { "Straight Rock", detail::beat (16, 4, {
        { bass,       "X.......X.X....." },
        { snare,      "....X.......X..." },
        { closedHat,  "X.X.X.X.X.X.X.X." } }) },
    { "Electro Funk", detail::beat (32, 4, {
        { bass,       "X..X......X..X..X..X....X.X....." },
        { snare,      "....X.......X.......X.......X..." },
        { claps,      "....X.......X.......X.......X.X." },
        { closedHat,  "XoXoXoXoXoXoXo..XoXoXoXoXoXoXo.." },
        { openHat,    "..............X...............X." },
        { cowbell,    "......X..X............X..X......" } }) },
    { "Four To The Floor", detail::beat (16, 4, {
        { bass,       "X...X...X...X..." },
        { claps,      "....X.......X..." },
        { closedHat,  "Xoo.Xoo.Xoo.Xoo." },
        { openHat,    "...X...X...X...X" },
        { tambourine, "..X...X...X...X." } }) },
    { "Half Time", detail::beat (32, 4, {
        { bass,       "X.........X.....X..X......X....." },
        { snare,      "........X...............X......." },
        { closedHat,  "X.o.X.o.X.o.X.o.X.o.X.o.X.o.X.o." },
        { crash,      "X..............................." } }) },
    { "Sidestick Ballad", detail::beat (32, 4, {
        { bass,       "X.......X.X.....X.......X.....X." },
        { sidestick,  "....X.......X.......X.......X..." },
        { ride,       "X.o.X.o.X.o.X.o.X.o.X.o.X.o.X.o." },
        { hiConga,    "..............o...............X." },
        { loConga,    "...............X...............o" } }) },
    { "Tom Drive", detail::beat (32, 4, {
        { bass,       "X...X...X...X...X...X...X...X..." },
        { snare,      "....X.......X.......X.......X..." },
        { loTom,      "X.oX..o...oX..o.X.oX..o........." },
        { midTom,     "..........................X.X..." },
        { hiTom,      "........................X......." } }) },
    { "Shuffle", detail::beat (24, 6, {
        { bass,       "X.........X.X..........." },
        { snare,      "......X...........X....." },
        { closedHat,  "X...o.X...o.X...o.X...o." } }) },
    { "Boom Bap", detail::beat (32, 4, {
        { bass,       "X......X..X.....X......X..X..X.." },
        { snare,      "....X..o....X..o....X..o....X..." },
        { closedHat,  "X.X.X.X.X.X.X.X.X.X.X.X.X.X.X..." },
        { openHat,    "..............................X." } }) },
    { "Latin Pop", detail::beat (32, 4, {
        { bass,       "X.....X.X.....X.X.....X.X.....X." },
        { sidestick,  "X.....X.....X.......X...X......." },
        { closedHat,  "X.o.X.o.X.o.X.o.X.o.X.o.X.o.X.o." },
        { hiConga,    "..o.X.....o.X.....o.X.....o.X..." },
        { loConga,    "..............XX..............XX" },
        { cabasa,     "XooXXooXXooXXooXXooXXooXXooXXooX" } }) },
    { "New Wave", detail::beat (16, 4, {
        { bass,       "X.X.....X.X....." },
        { snare,      "....X.......X..." },
        { claps,      "............X..." },
        { closedHat,  "XoXoXoXoXoXoXoXo" },
        { tambourine, "....X.......X..." } }) },
    { "Slow Jam", detail::beat (32, 4, {
        { bass,       "X..o..X...X.....X..o..X.......X." },
        { snare,      "....X.......X..o....X.......X..." },
        { claps,      "............X...............X..." },
        { closedHat,  "X.ooX.o.X.ooX.o.X.ooX.o.X.ooX.o." },
        { cowbell,    "..............o.........o.....o." } }) },
    { "Six Eight", detail::beat (24, 4, {
        { bass,       "X.........X.X..........." },
        { snare,      "......X...........X....." },
        { closedHat,  "X.o.o.X.o.o.X.o.o.X.o.o." } }) },
    { "March", detail::beat (16, 4, {
        { bass,       "X.......X......." },
        { snare,      "X.ooX.o.X.ooXooo" },
        { crash,      "X..............." } }) },
    { "Fill, Toms", detail::beat (16, 4, {
        { bass,       "X...X...X...X..." },
        { snare,      "X.XX............" },
        { hiTom,      "....XX.X........" },
        { midTom,     "........XX.X...." },
        { loTom,      "............XXXX" } }) },
    { "Fill, Snare", detail::beat (16, 4, {
        { bass,       "X.......X......." },
        { snare,      "o.o.o.o.X.X.XXXX" },
        { closedHat,  "X...X...X...X..." } }) },
}};

inline DrumPattern startingPattern (int index) noexcept
{
    return index < (int) beats.size() ? beats[(std::size_t) index].pattern : DrumPattern();
}
} // namespace omega::lmdrum
