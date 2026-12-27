#pragma once

#include <Sequencer/DrumSequencer.h>

#include <array>

namespace omega::rd78
{
enum Voice
{
    bassDrum, snare, rimshot, clap, hiHat, cymbal, maracas, claves, cowbell, highBongo, lowBongo, lowConga,
    tambourine, guiro, metallicBeat, longGuiro, // a short scrape and a long one, from the same circuit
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

// One bar of sixteenths, 12 of them a waltz; or of triplets, 3 to a quarter note, or 6.
template <std::size_t N>
constexpr DrumPattern bar (int length, int stepsPerQuarter, const char* accents, const Line (&lines)[N])
{
    DrumPattern p;
    p.length = length;
    p.stepsPerQuarter = stepsPerQuarter;
    p.accents = drumRow (accents);
    for (const auto& line : lines)
        p.hits[(std::size_t) line.voice] = drumRow (line.steps);
    return p;
}
template <std::size_t N>
constexpr DrumPattern sixteenths (const char* accents, const Line (&lines)[N]) { return bar (16, 4, accents, lines); }
template <std::size_t N>
constexpr DrumPattern triplets (const char* accents, const Line (&lines)[N]) { return bar (12, 3, accents, lines); }

inline constexpr const char *all = "xxxxxxxxxxxxxxxx", *eighths = "x.x.x.x.x.x.x.x.";
} // namespace detail

// The original's 34 rhythms, an A and a B for each key, read from its notation (docs/rd78/design.md, "Rhythms").
inline constexpr int numRhythms = 34;
inline constexpr std::array<Rhythm, numRhythms> rhythms {{
    { "Waltz A", detail::bar (12, 4, "........x...", {
        { cymbal,    "x.......x..." },
        { snare,     "....x...x..." },
        { bassDrum,  "x..........." } }) },
    { "Waltz B", detail::bar (12, 4, "........x...", {
        { cymbal,    "x......xx..." },
        { snare,     "....x...x..." },
        { bassDrum,  "x..........." } }) },
    { "Shuffle A", detail::triplets ("x..x..x..x..", {
        { cymbal,    "x.xx.xx.xx.x" },
        { snare,     "...x.....x.." },
        { bassDrum,  "x....xx....." } }) },
    { "Shuffle B", detail::triplets ("x..x..x..x..", {
        { cymbal,    "x.xx.xx.xx.x" },
        { snare,     "..x..x..x..x" },
        { bassDrum,  "x.....x....." } }) },
    { "Slow Rock A", detail::triplets ("x..x..x..x..", {
        { hiHat,     "xxxxxxxxxxxx" },
        { snare,     "...x.....x.." },
        { bassDrum,  "x....xx....x" } }) },
    { "Slow Rock B", detail::triplets ("x..x..x..x..", {
        { hiHat,     "xxxxxxxxxxxx" },
        { snare,     "...x.....x.." },
        { bassDrum,  "x....xx...xx" } }) },
    { "Swing A", detail::triplets ("x..x..x..x..", {
        { cymbal,    "x....xx....x" },
        { maracas,   "...x.....x.." },
        { bassDrum,  "x.....x....." } }) },
    { "Swing B", detail::triplets ("........x...", {
        { cymbal,    "x....xx....x" },
        { maracas,   "...x.....x.." },
        { snare,     ".....x..x..." },
        { bassDrum,  "x.....x....." } }) },
    { "Foxtrot", detail::sixteenths ("............x...", {
        { maracas,   "x.......x......." },
        { cymbal,    "....x.......x..." },
        { snare,     "....x.......x..." },
        { bassDrum,  "x.......x......." } }) },
    { "Tango", detail::sixteenths ("..............x.", {
        { snare,     "x...x...x...x.x." },
        { cymbal,    "..............x." },
        { bassDrum,  "x...x...x...x.x." } }) },
    { "Boogie A", detail::triplets ("x..x..x..x..", {
        { cymbal,    "x..x..x..x.." },
        { maracas,   "........x..." },
        { snare,     "...x.....x.." },
        { bassDrum,  "x.....x.x..." } }) },
    { "Boogie B", detail::triplets ("x..x..x..x..", {
        { cymbal,    "x..x..x..x.." },
        { maracas,   "..x..x..x..x" },
        { snare,     "...x.....x.." },
        { bassDrum,  "x.x...x.x..." } }) },
    { "Enka A", detail::sixteenths ("x.......x.......", {
        { hiHat,     detail::eighths },
        { snare,     "..xx..x...xx..x." },
        { bassDrum,  "x...x...x...x..." } }) },
    { "Enka B", detail::sixteenths ("......x.x.......", {
        { hiHat,     detail::eighths },
        { snare,     "..xxx.....x...x." },
        { bassDrum,  "x.....x.x...x..." } }) },
    { "Bossa Nova A", detail::sixteenths ("....x.......x...", {
        { maracas,   detail::all },
        { cymbal,    "x.....x......x.." },
        { rimshot,   "x..x..x...x..x.." },
        { bassDrum,  "x..xx..xx..xx..x" } }) },
    { "Bossa Nova B", detail::sixteenths ("....x.......x...", {
        { maracas,   detail::all },
        { cymbal,    "x.....x......x.." },
        { rimshot,   "x.x..x..x.x..x.." },
        { bassDrum,  "x..xx..xx..xx..x" } }) },
    { "Samba A", detail::sixteenths ("x....x...x.x..x.", {
        { maracas,   detail::all },
        { cymbal,    "..x...x...x...x." },
        { cowbell,   "x.x....x.x.x...." },
        { highBongo, "x.x....x.x.x...." },
        { lowBongo,  "....xx......xxx." } }) },
    { "Samba B", detail::sixteenths ("x..xx..x.x.xx...", {
        { snare,     detail::all },
        { maracas,   "..x...x...x...x." },
        { cowbell,   "x.x.xx.x.xxxx..." },
        { highBongo, "...xx......xx..." },
        { lowBongo,  "x......xxx...x.." },
        { bassDrum,  "x..xx..xx..xx..x" } }) },
    { "Mambo", detail::sixteenths ("...xx..x..xxx..x", {
        { maracas,   detail::all },
        { cowbell,   detail::eighths },
        { highBongo, "...xx......xx..." },
        { lowConga,  "......xx......xx" },
        { bassDrum,  "x..x..x.x..x..x." } }) },
    { "Cha Cha", detail::sixteenths ("..x.x..x..x.x..x", {
        { maracas,   detail::all },
        { cymbal,    "..x...x...x...x." },
        { cowbell,   "x.xxx.x.x.xxx.x." },
        { lowConga,  "......xx......xx" },
        { bassDrum,  "x..xx...x..xx..." } }) },
    { "Beguine", detail::sixteenths (".x.......x......", {
        { maracas,   detail::all },
        { cymbal,    ".x.......x......" },
        { claves,    "x..x..x...x.x..." },
        { highBongo, ".x.x.x.x.x.x.x.x" },
        { lowBongo,  "x...x.x.x...x.x." },
        { bassDrum,  "x...x.x.x...x.x." } }) },
    { "Rhumba", detail::sixteenths ("x.x..xx...x.xx..", {
        { maracas,   detail::all },
        { claves,    "x..x..x...x.x..." },
        { highBongo, ".xx.xx.x.xx.xx.x" },
        { lowBongo,  "x..x..x.x..x..x." },
        { bassDrum,  "x...x.x.x...x.x." } }) },
    { "Rock 1 A", detail::sixteenths ("x...x...x...x...", {
        { hiHat,     detail::eighths },
        { snare,     "....x.......x..." },
        { bassDrum,  "x.....x.x......." } }) },
    { "Rock 1 B", detail::sixteenths ("x...x...x...x...", {
        { hiHat,     detail::eighths },
        { snare,     "....x.x.....x..." },
        { bassDrum,  "x.......x......." } }) },
    { "Rock 2 A", detail::sixteenths ("x...x.....x.x...", {
        { hiHat,     detail::eighths },
        { snare,     "....x.......x..." },
        { bassDrum,  "x.......x.x....." } }) },
    { "Rock 2 B", detail::sixteenths ("..x.x.....x.x...", {
        { hiHat,     detail::eighths },
        { snare,     "....x.......x..." },
        { bassDrum,  "x.x...x...x....." } }) },
    { "Rock 3 A", detail::sixteenths ("x...x.....x.x...", {
        { hiHat,     detail::eighths },
        { snare,     "....x..x....x..." },
        { bassDrum,  "x.......x.x....." } }) },
    { "Rock 3 B", detail::sixteenths ("x...x.....x.x...", {
        { hiHat,     detail::eighths },
        { snare,     "....x..x....x..." },
        { bassDrum,  "x..x.x..x.x....x" } }) },
    { "Rock 4 A", detail::sixteenths ("x...x...x.x.x...", {
        { maracas,   detail::all },
        { cymbal,    "..x.......x....." },
        { snare,     "....x.......x..." },
        { bassDrum,  "x......xx.x....x" } }) },
    { "Rock 4 B", detail::sixteenths ("x.x.x...x...x...", {
        { maracas,   detail::all },
        { cymbal,    "..x.......x....." },
        { snare,     "....x..x....x..." },
        { bassDrum,  "x.x..x..x......x" } }) },
    { "Disco 1 A", detail::sixteenths ("....x.......x...", {
        { maracas,   detail::eighths },
        { cymbal,    "..x..........x.." },
        { snare,     "....x.......x..." },
        { bassDrum,  "x......xx......." } }) },
    { "Disco 1 B", detail::sixteenths ("....x........x..", {
        { maracas,   detail::eighths },
        { cymbal,    "..x..........x.." },
        { snare,     "....x........x.." },
        { bassDrum,  "x......xx....x.." } }) },
    { "Disco 2 A", detail::sixteenths ("....x.......x...", {
        { maracas,   "..x...x...x...x." },
        { cymbal,    "x...........x..." },
        { snare,     "....x.......x..." },
        { lowConga,  "..x...x.....x..." },
        { bassDrum,  "....x.......x..." } }) },
    { "Disco 2 B", detail::sixteenths ("....x.......x...", {
        { maracas,   "..x...x...x...x." },
        { cymbal,    "x...........x..." },
        { snare,     "....x.......x..." },
        { lowConga,  "....x.......x..." },
        { bassDrum,  "....x.......x.x." } }) },
}};

// VARIATION's bars, in the order of its knob from OFF.
enum Variation { variationOff, otherRhythm, silentBar, firstFill, lastFill = firstFill + 6, rollBongo, rollSnare, numVariations };

inline constexpr std::array<DrumPattern, numVariations - firstFill> fills {{
    detail::bar (12, 4, "........x...", {
        { cymbal,    "x...x..xx..x" },
        { snare,     "....x...x..." },
        { bassDrum,  "x..........." } }),
    detail::triplets ("x.....x..x..", {
        { cymbal,    "x.x..x......" },
        { snare,     "..x..x...x.." },
        { lowConga,  ".........xx." },
        { bassDrum,  "x.....x.xxxx" } }),
    detail::bar (24, 6, "x.....x.....x.....x.....", {
        { cymbal,    "......x.x.x.x..........." },
        { snare,     "x.x.x.............xx.xx." },
        { lowConga,  "......x.x.x...........x." },
        { bassDrum,  "x.x.x.....x.x..........." } }),
    detail::sixteenths ("x...x...x...x...", {
        { snare,     "x.x.x.xx.x.xxxx." },
        { bassDrum,  "x...x...x...x..." } }),
    detail::sixteenths ("x...x.....x..xx.", {
        { hiHat,     detail::eighths },
        { snare,     "....x.......xx.." },
        { lowConga,  "..............x." },
        { bassDrum,  "x.......x.x...x." } }),
    detail::sixteenths ("x...x...x...x...", {
        { hiHat,     "x.x.x.x........." },
        { snare,     "....x...xxxx...." },
        { lowConga,  "............xxxx" },
        { bassDrum,  "x..............." } }),
    detail::sixteenths ("x.x...x...x.x.x.", {
        { cymbal,    "..x...x...x.x.x." },
        { snare,     "x.........x....." },
        { lowConga,  "..x.........x..." },
        { bassDrum,  "..x...x...x.x.x." } }),
    // The rolls: thirty-seconds, the drum over and over.
    detail::bar (32, 8, "x.......x.......x.......x.......", { { highBongo, "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx" } }),
    detail::bar (32, 8, "x.......x.......x.......x.......", { { snare, "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx" } }),
}};
} // namespace omega::rd78
