#pragma once

#include "Audio/Rd8Params.h"

#include <Sequencer/DrumSteps.h>

#include <array>
#include <cstdint>

namespace omega::rd8
{
inline constexpr int firstFill = 12; // of each sixteen patterns the last four are the fills

// RAND: new steps for one strip, on the places it is likely to play. The others stay as they are. Any thread.
inline void randomiseVoice (DrumSequencer& s, int pattern, int voice, std::uint32_t& dice) noexcept
{
    const auto p = s.pattern (pattern);
    const int length = p.lengths[(std::size_t) voice] > 0 ? p.lengths[(std::size_t) voice] : p.length;
    const auto chance = [&dice] (int percent) { return (int) (nextRandom (dice) % 100) < percent; };
    for (int step = 0; step < length; ++step)
    {
        const int beat = step / p.stepsPerQuarter, within = step % p.stepsPerQuarter;
        const bool onBeat = within == 0, offBeat = 2 * within == p.stepsPerQuarter;
        int percent = onBeat ? 14 : 18;
        switch (voice)
        {
            case accent:    percent = onBeat ? 45 : 12; break;
            case bassDrum:  percent = step == 0 ? 100 : onBeat ? (beat % 2 == 0 ? 80 : 25) : 20; break;
            case snare:
            case handClap:  percent = onBeat ? (beat % 2 == 1 ? 95 : 0) : 7; break;
            case cowbell:   percent = onBeat || offBeat ? 45 : 25; break;
            case cymbal:    percent = step == 0 ? 80 : 1; break;
            case openHat:   percent = offBeat ? 45 : 4; break;
            case closedHat: percent = onBeat || offBeat ? 90 : 50; break;
            default: break;
        }
        s.setHit (pattern, voice, step, chance (percent));
    }
}

// ---- What a new instrument starts with: twelve beats of our own and four fills, then empty patterns.

struct Beat
{
    const char* name;
    DrumPattern pattern;
};

namespace detail
{
struct Line { Voice voice; const char* steps; const char* maybe = ""; const char* flam = ""; };

template <std::size_t N>
constexpr DrumPattern beat (int length, int stepsPerQuarter, const Line (&lines)[N])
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
} // namespace detail

inline constexpr std::array<Beat, 16> beats {{
    { "Low End", detail::beat (32, 4, {
        { accent,    "x.......x.......x.........x....." },
        { bassDrum,  "x.....x...x.....x..x......x....." },
        { snare,     "....x.......x.......x.......x..." },
        { closedHat, "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.", "...............x.............x.x" },
        { openHat,   "..............x................." } }) },
    { "Starship", detail::beat (32, 4, {
        { accent,    "x...x.......x...x...x.......x..." },
        { bassDrum,  "x.....x.........x.....x...x....." },
        { snare,     "....x.......x.......x.......x..." },
        { cowbell,   "x.x..x.x.x..x.x.x.x..x.x.x..x.x." },
        { closedHat, "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx" },
        { rimShot,   "...x.......x.......x.......x...." } }) },
    { "Bedroom Slow", detail::beat (32, 4, {
        { accent,    "x...............x..............." },
        { bassDrum,  "x.........x.....x.......x.x....." },
        { handClap,  "....x.......x.......x.......x..." },
        { rimShot,   "..x..x....x..x....x..x....x..x.." },
        { midTom,    "..............x...............xx" },
        { closedHat, "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x." } }) },
    { "Four Walls", detail::beat (16, 4, {
        { accent,    "x...x...x...x..." },
        { bassDrum,  "x...x...x...x..." },
        { handClap,  "....x.......x..." },
        { openHat,   "..x...x...x...x." },
        { closedHat, "xx.xxx.xxx.xxx.x" },
        { rimShot,   "...x..x....x....", "..............x." } }) },
    { "Trunk Rattle", detail::beat (32, 4, {
        { accent,    "x.......x.......x.......x......." },
        { bassDrum,  "x......x..x.....x.....x....x..x." },
        { handClap,  "........x...............x......." },
        { snare,     "........x...............x......." },
        { closedHat, "x.x.x.xxx.x.x.x.x.x.x.x.x.xxx.xx" },
        { openHat,   "..............................x." } }) },
    { "Conga Line", detail::beat (32, 4, {
        { accent,    "x..x..x...x..x..x..x..x...x..x.." },
        { bassDrum,  "x...x...x...x...x...x...x...x..." },
        { lowTom,    "......xx......x.......xx......x." },
        { midTom,    "x..x......x.....x..x......x....." },
        { hiTom,     "..x.x...x...xx....x.x...x...xx.x" },
        { rimShot,   "x..x..x...x.....x..x..x...x....." },
        { closedHat, "..x...x...x...x...x...x...x...x." } }) },
    { "Skyline", detail::beat (32, 4, {
        { accent,    "x...x...x...x...x...x...x...x..." },
        { bassDrum,  "x..x..x...x.x...x..x..x...x...x." },
        { snare,     "....x.......x.......x.......x..x" },
        { closedHat, "x.xxx.xxx.xxx.xxx.xxx.xxx.xxx.xx" },
        { cowbell,   "..x...x......x....x...x......x.." },
        { cymbal,    "x..............................." } }) },
    { "Half Speed", detail::beat (32, 4, {
        { accent,    "x...............x..............." },
        { bassDrum,  "x.....x..............xx........." },
        { snare,     "................x..............." },
        { handClap,  "................x..............." },
        { closedHat, "x...x...x...x...x...x...x.x.xxxx" },
        { openHat,   "............x..................." },
        { lowTom,    "..........................x..x.." } }) },
    { "Swinger", detail::beat (24, 6, {
        { accent,    "x.....x.....x.....x....." },
        { bassDrum,  "x.........x.x.....x....." },
        { snare,     "......x...........x....x" },
        { closedHat, "x...x.x...x.x...x.x...x." } }) },
    { "Machine Soul", detail::beat (32, 4, {
        { accent,    "x...x...x...x...x...x...x...x..." },
        { bassDrum,  "x..x....x.......x..x....x....x.." },
        { snare,     "....x.......x.......x.......x...", "", "............................x..." },
        { handClap,  "............x...............x..." },
        { closedHat, "xxxxxxxxxxxxxx.xxxxxxxxxxxxxxx.x" },
        { openHat,   "..............x...............x." },
        { hiTom,     ".......................x........", "...............x................" } }) },
    { "Shaker Room", detail::beat (16, 4, {
        { accent,    "x.....x.....x..." },
        { bassDrum,  "x.....x...x....." },
        { snare,     "....x.......x..." },
        { handClap,  "xxxxxxxxxxxxxxxx" },
        { rimShot,   "x..x..x...x.x..." } }) },
    { "Odd Round", [] {
        auto p = detail::beat (16, 4, {
            { accent,    "x...x...x...x..." },
            { bassDrum,  "x...x...x...x..." },
            { snare,     "....x.......x..." },
            { cowbell,   "x....x." },
            { rimShot,   "x..x." },
            { closedHat, "x.xxx.xxx.xxx.xx" } });
        p.lengths[(std::size_t) cowbell] = 7;
        p.lengths[(std::size_t) rimShot] = 5;
        return p;
    }() },
    { "Fill, Toms", detail::beat (16, 4, {
        { accent,    "x...x...x...x..." },
        { bassDrum,  "x.......x......." },
        { snare,     "x..............." },
        { hiTom,     "..xxx..........." },
        { midTom,    "......xxx......." },
        { lowTom,    "..........xx.xxx" } }) },
    { "Fill, Snare", [] {
        auto p = detail::beat (16, 4, {
            { accent,    "x.......x...x..." },
            { bassDrum,  "x...x...x...x..." },
            { snare,     "x...x...x.x.xxxx" },
            { closedHat, "x...x...x...x..." } });
        p.twice[(std::size_t) snare] = drumRow ("............xx..");
        p.often[(std::size_t) snare] = drumRow ("..............xx");
        return p;
    }() },
    { "Fill, Claps", detail::beat (16, 4, {
        { accent,    "x...x...x...x..." },
        { bassDrum,  "x..x..x..x..x..." },
        { handClap,  "....x..x..x.x.xx" },
        { openHat,   "..............x." },
        { closedHat, "xxxxxxxxxxxxxx.." } }) },
    { "Fill, Drop", detail::beat (16, 4, {
        { accent,    "x..............." },
        { bassDrum,  "x..............." },
        { cymbal,    "x..............." },
        { cowbell,   "........x.x.xxxx" },
        { rimShot,   "............x..x" } }) },
}};

inline DrumPattern startingPattern (int index) noexcept
{
    return index < (int) beats.size() ? beats[(std::size_t) index].pattern : DrumPattern();
}
} // namespace omega::rd8
