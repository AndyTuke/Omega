#pragma once

#include <Sequencer/DrumSequencer.h>

#include <array>

namespace omega::minipops7
{
// The voices, in the order of the panel's 13 instruments; the snare and the cymbal each have two.
enum Voice
{
    bassDrum, snare1, snare2, cymbal1, cymbal2, lowBongo, highBongo, conga,
    claves, cowbell, hiHat, rimshot, quijada, tambourine, guiro,
    numVoices
};

struct Rhythm
{
    const char* name;
    DrumPattern pattern;
};

namespace detail
{
struct Line { Voice voice; const char* steps; };

// 12 steps are a waltz in eighths, 16 plain eighths, 24 eighth triplets and 32 sixteenths.
template <std::size_t N>
constexpr DrumPattern rhythm (int length, const Line (&lines)[N])
{
    DrumPattern p;
    p.length = length;
    p.stepsPerQuarter = length == 24 ? 3 : length == 32 ? 4 : 2;
    for (const auto& line : lines)
        p.hits[(std::size_t) line.voice] = drumRow (line.steps);
    return p;
}
} // namespace detail

// The original's 20 rhythms, two bars each, read from its diode board (docs/minipops7/design.md, "Rhythms").
inline constexpr std::array<Rhythm, 20> rhythms {{
    { "Waltz", detail::rhythm (12, {
        { cymbal1,   "x.....x....." },
        { bassDrum,  "x.....x....." },
        { snare2,    "..x.x...x.x." } }) },
    { "Samba", detail::rhythm (16, {
        { bassDrum,  "x...x...x...x..." },
        { conga,     "......x.......x." },
        { hiHat,     "xxxxxxxxxxxxxxxx" },
        { cowbell,   "x.x.xx.x.x.x.xx." } }) },
    { "Mambo", detail::rhythm (16, {
        { hiHat,     "xxxxxxxxxxxxxxxx" },
        { conga,     "......xx......xx" },
        { bassDrum,  "...x.......x...." },
        { cowbell,   "x.x.x.x.x.x.x.x." } }) },
    { "Rumba", detail::rhythm (32, {
        { bassDrum,  "x.......x...x...x.......x...x..." },
        { conga,     "............x.x.............x.x." },
        { hiHat,     "x.xxx.x.x.x.x.x.x.xxx.x.x.x.x.x." },
        { lowBongo,  "x.....x.x.......x.....x.x......." },
        { claves,    "x.....x.....x.......x...x......." },
        { highBongo, "....x.....x.........x.....x....." } }) },
    { "Tango", detail::rhythm (16, {
        { hiHat,     "x.x.x.x.x.x.x.x." },
        { bassDrum,  "x.x.x.x.x.x.x.x." },
        { cymbal1,   ".......x.......x" },
        { snare2,    ".......x.......x" } }) },
    { "Bossa Nova", detail::rhythm (16, {
        { bassDrum,  "x..xx..xx..xx..x" },
        { hiHat,     "xxxxxxxxxxxxxxxx" },
        { cowbell,   "x..x..x...x..x.." } }) },
    { "Rock 1", detail::rhythm (16, {
        { hiHat,     "xxxxxxxxxxxxxxxx" },
        { bassDrum,  "x..xx..xx..xx..x" },
        { snare1,    "..x...x...x...x." } }) },
    { "Rock 3", detail::rhythm (32, {
        { bassDrum,  "x.....x.x.x...x.x.....x.x.x...x." },
        { hiHat,     "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x." },
        { snare1,    "....x.......x.......x.......x..." },
        { snare2,    "x......xxx..x...x......xxx..x..." } }) },
    { "March 2/4", detail::rhythm (24, {
        { bassDrum,  "x.....x.....x.....x....." },
        { snare2,    "...x.....x.....x.....x.." } }) },
    { "Swing", detail::rhythm (32, {
        { bassDrum,  "x...x...x...x...x...x...x...x..." },
        { cymbal2,   "x...x..xx...x..xx...x..xx...x..x" },
        { snare2,    "....x.......x.......x.......x..." } }) },
    { "Jazz Waltz", detail::rhythm (12, {
        { cymbal1,   "x.....x....." },
        { bassDrum,  "x.....x....." },
        { snare2,    ".xx.x..xx.x." } }) },
    { "Meringue", detail::rhythm (16, {
        { bassDrum,  "x..xx...x..xx..." },
        { conga,     "......x.......x." },
        { hiHat,     "xxxxxxxxxxxxxxxx" },
        { cowbell,   "x..xx...xx.xx..." } }) },
    { "Cha-Cha", detail::rhythm (16, {
        { hiHat,     "xxxxxxxxxxxxxxxx" },
        { conga,     "......xx......xx" },
        { bassDrum,  "...x.......x...." },
        { cowbell,   "x.x.xxx.xxx.xxx." } }) },
    { "Beguine", detail::rhythm (16, {
        { bassDrum,  "x...x.x.x...x.x." },
        { conga,     "......xx......xx" },
        { hiHat,     "xx.xxxxxxx.xxxxx" },
        { lowBongo,  "x...x.x.x...x.x." },
        { claves,    ".x.......x......" },
        { highBongo, ".x.x.x.x.x.x.x.x" } }) },
    { "Habanera", detail::rhythm (16, {
        { hiHat,     "x..xx.x.x..xx.x." },
        { bassDrum,  "x..xx.x.x..xx.x." },
        { cymbal1,   "x.......x......." } }) },
    { "Slow Rock", detail::rhythm (24, {
        { bassDrum,  "x.....x.....x.....x....." },
        { hiHat,     "xxxxxxxxxxxxxxxxxxxxxxxx" },
        { cowbell,   "...x.....x.....x.....x.." } }) },
    { "Rock 2", detail::rhythm (16, {
        { hiHat,     "xxxxxxxxxxxxxxxx" },
        { bassDrum,  "x..xx..xx..xx..x" },
        { snare1,    "..x..x....x..x.." } }) },
    { "Rock 4", detail::rhythm (32, {
        { bassDrum,  "x.......x...x.x.x.......x...x.x." },
        { hiHat,     "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x." },
        { snare1,    "....x.....x.........x.....x....." },
        { snare2,    "x......xx...x.x.x......xx...x.x." } }) },
    { "March 6/8", detail::rhythm (24, {
        { bassDrum,  "x..x..x..x..x..x..x..x.." },
        { cymbal2,   "x..x..x..x..x..x..x..x.." } }) },
    { "Latin Swing", detail::rhythm (32, {
        { bassDrum,  "x.......x...x...x.......x...x..." },
        { conga,     "............x..x............x..x" },
        { cymbal2,   "x...x..xx...x..xx...x..xx...x..x" },
        { highBongo, "....x...............x..........." } }) },
}};
} // namespace omega::minipops7
