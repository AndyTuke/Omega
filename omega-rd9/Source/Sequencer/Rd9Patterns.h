#pragma once

#include "Audio/Rd9Params.h"

#include <Sequencer/DesignerBeats.h>

#include <array>
#include <cstdint>

namespace omega::rd9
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
        int percent = onBeat ? 12 : 16;
        switch (voice)
        {
            case accent:    percent = onBeat ? 45 : 12; break;
            case bassDrum:  percent = step == 0 ? 100 : onBeat ? 85 : 10; break;
            case snare:
            case handClap:  percent = onBeat ? (beat % 2 == 1 ? 95 : 0) : 7; break;
            case closedHat: percent = onBeat || offBeat ? 80 : 55; break;
            case openHat:   percent = offBeat ? 60 : 3; break;
            case crash:     percent = step == 0 ? 80 : 1; break;
            case ride:      percent = offBeat ? 70 : onBeat ? 45 : 15; break;
            default: break;
        }
        s.setHit (pattern, voice, step, chance (percent));
    }
}

// What a new instrument starts with: twelve beats of our own and four fills, then empty patterns.
inline constexpr std::array<DrumBeat, 16> beats {{
    { "Warehouse", drumBeat (16, 4, {
        { accent,    "x...x...x...x..." },
        { bassDrum,  "x...x...x...x..." },
        { handClap,  "....x.......x..." },
        { closedHat, "xx.xxx.xxx.xxx.x" },
        { openHat,   "..x...x...x...x." } }) },
    { "Second City", drumBeat (32, 4, {
        { accent,    "x...x...x...x...x...x...x...x..." },
        { bassDrum,  "x...x...x...x...x...x...x...x.x." },
        { snare,     "....x.......x..x....x..x....x..." },
        { rimShot,   "..x..x....x..x....x..x....x..x.." },
        { openHat,   "..x...x...x...x...x...x...x...x." },
        { closedHat, "x..xx..xx..xx..xx..xx..xx..xx..x" } }) },
    { "Belleville Bus", drumBeat (32, 4, {
        { accent,    "x..x..x.x..x..x.x..x..x.x..x..x." },
        { bassDrum,  "x...x...x...x...x...x...x...x..." },
        { ride,      "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x." },
        { closedHat, ".x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x" },
        { lowTom,    "...x.....x.........x.....x..x..." },
        { hiTom,     "......x.....x.........x........x" } }) },
    { "Rolling", drumBeat (16, 4, {
        { accent,    "x...x...x...x..." },
        { bassDrum,  "x...x...x...x..." },
        { snare,     "x.xx.xx.x.xx.xxx" },
        { closedHat, "..x...x...x...x." } }) },
    { "Piano Morning", drumBeat (32, 4, {
        { accent,    "x...x...x...x...x...x...x...x..." },
        { bassDrum,  "x...x...x...x...x...x...x...x..." },
        { snare,     "....x.......x.......x.......x..x" },
        { handClap,  "....x.......x.......x.......x..." },
        { openHat,   "..x...x...x...x...x...x...x...x." },
        { closedHat, "x..x...xx..x...xx..x...xx..x...x" },
        { crash,     "x..............................." } }) },
    { "Break Room", drumBeat (32, 4, {
        { accent,    "x...x.......x...x...x.......x..." },
        { bassDrum,  "x.x.......x.....x.x.......xx...." },
        { snare,     "....x..x.x..x..x....x..x.x..x..." },
        { closedHat, "x.x.x.x.x.x.x...x.x.x.x.x.x.x.x." },
        { openHat,   "..............x................." } }) },
    { "Late Garage", drumBeat (32, 4, {
        { accent,    "x...x.......x...x...x.......x..." },
        { bassDrum,  "x.........x.....x......x..x....." },
        { snare,     "....x.......x.......x.......x..." },
        { rimShot,   ".......x.....x.........x...x...." },
        { closedHat, "x.xx..xxx.xx..x.x.xx..xxx.xx..xx", ".........x.............x........" },
        { openHat,   "......................x........." } }) },
    { "Slow Machine", drumBeat (32, 4, {
        { accent,    "x.......x.......x.......x......." },
        { bassDrum,  "x......x..x.....x.....x...x....." },
        { snare,     "........x...............x......." },
        { handClap,  "........x...............x......." },
        { closedHat, "x.x.x.x.x.x.x.xxx.x.x.x.x.x.xxxx" },
        { midTom,    "..............................x." },
        { lowTom,    "...............................x" } }) },
    { "Shuffle Floor", drumBeat (24, 6, {
        { accent,    "x.....x.....x.....x....." },
        { bassDrum,  "x.....x.....x.....x....." },
        { handClap,  "......x...........x....." },
        { closedHat, "x...x.x...x.x...x.x...x." },
        { openHat,   "...x.....x.....x.....x.." } }) },
    { "Tom Tour", drumBeat (32, 4, {
        { accent,    "x..x..x...x.x...x..x..x...x.x..." },
        { bassDrum,  "x...x...x...x...x...x...x...x..." },
        { lowTom,    "x.....x...x.....x.....x...x....." },
        { midTom,    "...x........x......x........x..." },
        { hiTom,     ".x......x.....x..x......x.....xx" },
        { rimShot,   "..x...x...x...x...x...x...x...x." } }) },
    { "Peak Time", drumBeat (32, 4, {
        { accent,    "x...x...x...x...x...x...x...x..." },
        { bassDrum,  "x...x...x...x...x...x...x...x..." },
        { handClap,  "....x.......x.......x.......x...", "", "............................x..." },
        { ride,      "..x...x...x...x...x...x...x...x." },
        { openHat,   "..x...x...x...x...x...x...x...x." },
        { closedHat, "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx" } }) },
    { "Odd Sock", [] {
        auto p = drumBeat (16, 4, {
            { accent,    "x...x...x...x..." },
            { bassDrum,  "x...x...x...x..." },
            { closedHat, "x.xxx.xxx.xxx.xx" },
            { rimShot,   "x..x..x" },
            { midTom,    "x...x.x...x" } });
        p.lengths[(std::size_t) rimShot] = 7;
        p.lengths[(std::size_t) midTom] = 11;
        return p;
    }() },
    { "Fill, Snare", [] {
        auto p = drumBeat (16, 4, {
            { accent,    "x...x...x.x.xxxx" },
            { bassDrum,  "x...x...x...x..." },
            { snare,     "x...x...x.x.xxxx" } });
        p.twice[(std::size_t) snare] = drumRow ("..............xx");
        return p;
    }() },
    { "Fill, Toms", drumBeat (16, 4, {
        { accent,    "x..x..x..x..x..." },
        { bassDrum,  "x...x...x...x..." },
        { hiTom,     "x.xx............" },
        { midTom,    "......x.xx......" },
        { lowTom,    "............xxxx" },
        { crash,     "x..............." } }) },
    { "Fill, Claps", drumBeat (16, 4, {
        { accent,    "x...x...x...x..." },
        { bassDrum,  "x...x...x...x..." },
        { handClap,  "x..x..x..x..x.xx" },
        { openHat,   "..x...x...x...x." } }) },
    { "Fill, Drop", drumBeat (16, 4, {
        { accent,    "x..............." },
        { bassDrum,  "x..............." },
        { crash,     "x..............." },
        { snare,     "............xxxx" },
        { closedHat, "x.x.x.x.x.x....." } }) },
}};

inline DrumPattern startingPattern (int index) noexcept
{
    return index < (int) beats.size() ? beats[(std::size_t) index].pattern : DrumPattern();
}
} // namespace omega::rd9
