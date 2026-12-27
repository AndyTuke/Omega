#pragma once

#include <Sequencer/DrumSequencer.h>
#include <Sequencer/DrumSteps.h>

#include <array>
#include <cstdint>

namespace omega::rd6
{
enum Voice { bassDrum, snare, lowTom, highTom, cymbal, clap, openHat, closedHat, numVoices };
inline constexpr int accentRow = -1;

// The INSTRUMENT knob's eight places. The sixth is the cymbal or the clap, by the SELECT switch.
inline constexpr int numPlaces = 8, cymbalOrClap = 5;
inline constexpr std::array<int, numPlaces> places { accentRow, bassDrum, snare, lowTom, highTom, cymbal, openHat, closedHat };

inline constexpr const char* voiceName (int voice) noexcept
{
    constexpr const char* names[numVoices] = { "Bass Drum", "Snare Drum", "Low Tom", "High Tom", "Cymbal", "Clap", "Open Hi-Hat", "Closed Hi-Hat" };
    return voice < 0 ? "Accent" : names[voice];
}

// ---- The panel's step keys on the shared sequencer. Any thread.

inline std::uint64_t stepsOf (const DrumPattern& p, int voice) noexcept { return voice < 0 ? p.accents : p.hits[(std::size_t) voice]; }

inline void setStep (DrumSequencer& s, int pattern, int voice, int step, bool on) noexcept
{
    if (voice < 0) s.setAccent (pattern, step, on);
    else           s.setHit (pattern, voice, step, on);
}

// The original leaves the factory empty. A new one of ours has eight beats to start from, and 24 empty patterns.
struct Beat { const char* name; const char* accent; std::array<const char*, numVoices> rows; int length = 16, stepsPerQuarter = 4; };
inline constexpr std::array<Beat, 8> beats {{
    //               accent              bass drum           snare               low tom             high tom            cymbal              clap                open hi-hat         closed hi-hat
    { "Silver Box",  "x...x...x...x...", { "x...x...x...x...", "....x.......x...", "", "", "", "", "..x...x...x...x.", "xx.xxx.xxx.xxx.x" } },
    { "Night Bus",   "x..x..x...x.....", { "x..x..x...x.....", "....x.......x..x", "", "", "", "............x...", "......x.......x.", "x.x.x.x.x.x.x.x." } },
    { "Post Punk",   "x.......x.......", { "x.x.....x.x.....", "....x.......x...", "..........x...x.", "......x...x.....", "x...............", "", "", "xxxxxxxxxxxxxxxx" } },
    { "Tin Foil",    "..x...x...x...x.", { "x...x...x...x...", "", "", "", "..x...x...x...x.", "....x.......x...", "", "x.xxx.xxx.xxx.xx" } },
    { "Tom Ladder",  "x.....x.....x...", { "x.......x.......", "....x.......x...", "x..x......x..x..", "..x..x..x......x", "", "", "......x.......x.", "x.x.x...x.x.x..." } },
    { "Broken",      "x.........x.....", { "x.x.......xx....", "....x..x.x..x..x", "", "", "", "", "......x.........", "x.x.x...x.x.x.x." } },
    { "Half Light",  "x.......x.......", { "x.........x.....", "........x.......", "", "...............x", "x...............", "", "....x...........", "x.x...x.x.x.x.x." } },
    { "Triplets",    "x..x..x..x..",     { "x....xx.....", "...x.....x..", "", "", "", "", "..x.....x...", "x.xx.xx.xx.x" }, 12, 3 },
}};

inline DrumPattern startingPattern (int index) noexcept
{
    DrumPattern p;
    if (index >= (int) beats.size())
        return p;
    const auto& b = beats[(std::size_t) index];
    p.length = b.length;
    p.stepsPerQuarter = b.stepsPerQuarter;
    p.accents = drumRow (b.accent);
    for (std::size_t v = 0; v < b.rows.size(); ++v)
        p.hits[v] = drumRow (b.rows[v]);
    return p;
}

// A pattern made up from a number: likely places for each instrument, so most of them are usable.
inline DrumPattern randomPattern (std::uint32_t seed, int length, int stepsPerQuarter) noexcept
{
    DrumPattern p;
    p.length = length;
    p.stepsPerQuarter = stepsPerQuarter;
    std::uint32_t state = seed | 1u;
    const auto chance = [&state] (int percent) { return (int) (nextRandom (state) % 100) < percent; };
    const bool claps = chance (35), toms = chance (45), four = chance (50);
    for (int step = 0; step < length; ++step)
    {
        const int beat = step / stepsPerQuarter, within = step % stepsPerQuarter;
        const bool on = within == 0, off = within * 2 == stepsPerQuarter, back = on && beat % 2 == 1;
        const auto put = [&] (int v, int percent) { if (chance (percent)) p.hits[(std::size_t) v] |= std::uint64_t { 1 } << step; };
        put (bassDrum, step == 0 ? 100 : on ? (four ? 95 : beat % 2 == 0 ? 60 : 15) : four ? 4 : 20);
        put (claps ? clap : snare, back ? 95 : 5);
        put (lowTom, toms ? (on ? 8 : 18) : 0);
        put (highTom, toms ? (on ? 6 : 16) : 0);
        put (cymbal, step == 0 ? 25 : 1);
        put (openHat, off ? 40 : 3);
        put (closedHat, on || off ? 85 : 50);
        if (chance (on ? 35 : 10))
            p.accents |= std::uint64_t { 1 } << step;
    }
    return p;
}
} // namespace omega::rd6
