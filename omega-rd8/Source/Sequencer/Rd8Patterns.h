#pragma once

#include "Audio/Rd8Params.h"

#include <Sequencer/DesignerBeats.h>

#include <array>
#include <cstdint>

namespace omega::rd8
{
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

inline constexpr std::array<DrumBeat, 16> beats {{
    { "Low End", drumBeat (32, 4, {
        { accent,    "x.......x.......x.........x....." },
        { bassDrum,  "x.....x...x.....x..x......x....." },
        { snare,     "....x.......x.......x.......x..." },
        { closedHat, "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.", "...............x.............x.x" },
        { openHat,   "..............x................." } }) },
    { "Starship", drumBeat (32, 4, {
        { accent,    "x...x.......x...x...x.......x..." },
        { bassDrum,  "x.....x.........x.....x...x....." },
        { snare,     "....x.......x.......x.......x..." },
        { cowbell,   "x.x..x.x.x..x.x.x.x..x.x.x..x.x." },
        { closedHat, "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx" },
        { rimShot,   "...x.......x.......x.......x...." } }) },
    { "Bedroom Slow", drumBeat (32, 4, {
        { accent,    "x...............x..............." },
        { bassDrum,  "x.........x.....x.......x.x....." },
        { handClap,  "....x.......x.......x.......x..." },
        { rimShot,   "..x..x....x..x....x..x....x..x.." },
        { midTom,    "..............x...............xx" },
        { closedHat, "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x." } }) },
    { "Four Walls", drumBeat (16, 4, {
        { accent,    "x...x...x...x..." },
        { bassDrum,  "x...x...x...x..." },
        { handClap,  "....x.......x..." },
        { openHat,   "..x...x...x...x." },
        { closedHat, "xx.xxx.xxx.xxx.x" },
        { rimShot,   "...x..x....x....", "..............x." } }) },
    { "Trunk Rattle", drumBeat (32, 4, {
        { accent,    "x.......x.......x.......x......." },
        { bassDrum,  "x......x..x.....x.....x....x..x." },
        { handClap,  "........x...............x......." },
        { snare,     "........x...............x......." },
        { closedHat, "x.x.x.xxx.x.x.x.x.x.x.x.x.xxx.xx" },
        { openHat,   "..............................x." } }) },
    { "Conga Line", drumBeat (32, 4, {
        { accent,    "x..x..x...x..x..x..x..x...x..x.." },
        { bassDrum,  "x...x...x...x...x...x...x...x..." },
        { lowTom,    "......xx......x.......xx......x." },
        { midTom,    "x..x......x.....x..x......x....." },
        { hiTom,     "..x.x...x...xx....x.x...x...xx.x" },
        { rimShot,   "x..x..x...x.....x..x..x...x....." },
        { closedHat, "..x...x...x...x...x...x...x...x." } }) },
    { "Skyline", drumBeat (32, 4, {
        { accent,    "x...x...x...x...x...x...x...x..." },
        { bassDrum,  "x..x..x...x.x...x..x..x...x...x." },
        { snare,     "....x.......x.......x.......x..x" },
        { closedHat, "x.xxx.xxx.xxx.xxx.xxx.xxx.xxx.xx" },
        { cowbell,   "..x...x......x....x...x......x.." },
        { cymbal,    "x..............................." } }) },
    { "Half Speed", drumBeat (32, 4, {
        { accent,    "x...............x..............." },
        { bassDrum,  "x.....x..............xx........." },
        { snare,     "................x..............." },
        { handClap,  "................x..............." },
        { closedHat, "x...x...x...x...x...x...x.x.xxxx" },
        { openHat,   "............x..................." },
        { lowTom,    "..........................x..x.." } }) },
    { "Swinger", drumBeat (24, 6, {
        { accent,    "x.....x.....x.....x....." },
        { bassDrum,  "x.........x.x.....x....." },
        { snare,     "......x...........x....x" },
        { closedHat, "x...x.x...x.x...x.x...x." } }) },
    { "Machine Soul", drumBeat (32, 4, {
        { accent,    "x...x...x...x...x...x...x...x..." },
        { bassDrum,  "x..x....x.......x..x....x....x.." },
        { snare,     "....x.......x.......x.......x...", "", "............................x..." },
        { handClap,  "............x...............x..." },
        { closedHat, "xxxxxxxxxxxxxx.xxxxxxxxxxxxxxx.x" },
        { openHat,   "..............x...............x." },
        { hiTom,     ".......................x........", "...............x................" } }) },
    { "Shaker Room", drumBeat (16, 4, {
        { accent,    "x.....x.....x..." },
        { bassDrum,  "x.....x...x....." },
        { snare,     "....x.......x..." },
        { handClap,  "xxxxxxxxxxxxxxxx" },
        { rimShot,   "x..x..x...x.x..." } }) },
    { "Odd Round", [] {
        auto p = drumBeat (16, 4, {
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
    { "Fill, Toms", drumBeat (16, 4, {
        { accent,    "x...x...x...x..." },
        { bassDrum,  "x.......x......." },
        { snare,     "x..............." },
        { hiTom,     "..xxx..........." },
        { midTom,    "......xxx......." },
        { lowTom,    "..........xx.xxx" } }) },
    { "Fill, Snare", [] {
        auto p = drumBeat (16, 4, {
            { accent,    "x.......x...x..." },
            { bassDrum,  "x...x...x...x..." },
            { snare,     "x...x...x.x.xxxx" },
            { closedHat, "x...x...x...x..." } });
        p.twice[(std::size_t) snare] = drumRow ("............xx..");
        p.often[(std::size_t) snare] = drumRow ("..............xx");
        return p;
    }() },
    { "Fill, Claps", drumBeat (16, 4, {
        { accent,    "x...x...x...x..." },
        { bassDrum,  "x..x..x..x..x..." },
        { handClap,  "....x..x..x.x.xx" },
        { openHat,   "..............x." },
        { closedHat, "xxxxxxxxxxxxxx.." } }) },
    { "Fill, Drop", drumBeat (16, 4, {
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
