#pragma once

#include "Sequencer/Rd78Rhythms.h"

#include <Sequencer/DrumSteps.h>

#include <array>
#include <cstdint>

namespace omega::rd78
{
// The INSTRUMENT knob's twelve places; from the eighth a slide switch chooses between two. ACCENT is no voice.
inline constexpr int numPlaces = 12, firstSwitched = 7, numInstrumentSwitches = 4, accentRow = -1;

struct Place { int voice, other; };
inline constexpr std::array<Place, numPlaces> places {{
    { bassDrum, bassDrum }, { snare, snare }, { rimshot, rimshot }, { clap, clap }, { hiHat, hiHat }, { cymbal, cymbal }, { maracas, maracas },
    { claves, tambourine }, { highBongo, guiro }, { lowBongo, metallicBeat }, { lowConga, cowbell }, { accentRow, accentRow },
}};

inline constexpr const char* voiceName (int voice) noexcept
{
    constexpr const char* names[numVoices] = { "Bass Drum", "Snare Drum", "Rim Shot", "Clap", "Hi-Hat", "Cymbal", "Maracas", "Claves", "Cow Bell",
                                               "High Bongo", "Low Bongo", "Low Conga", "Tambourine", "Guiro", "Metallic Beat", "Long Guiro" };
    return voice < 0 ? "Accent" : names[voice];
}

// What each step key mutes, as printed under them.
inline constexpr int numMutes = 16;
inline constexpr std::array<int, numMutes> mutedBy { bassDrum, snare, rimshot, hiHat, cymbal, maracas, claves, highBongo,
                                                     lowBongo, lowConga, accentRow, clap, tambourine, guiro, metallicBeat, cowbell };

// ---- The panel's step keys on the shared sequencer. Any thread.

inline std::uint64_t stepsOf (const DrumPattern& p, int voice) noexcept { return voice < 0 ? p.accents : p.hits[(std::size_t) voice]; }

inline void setStep (DrumSequencer& s, int pattern, int voice, int step, bool on) noexcept
{
    if (voice < 0) s.setAccent (pattern, step, on);
    else           s.setHit (pattern, voice, step, on);
}

// The machine's own rhythms are in the sequencer after the player's patterns.
inline constexpr int numPatterns = DrumSequencer::numPatterns, firstRhythm = numPatterns;
static_assert (firstRhythm + numRhythms <= DrumSequencer::numSlots);

// A new instrument has four beats of ours and 28 empty patterns.
inline DrumPattern startingPattern (int index) noexcept
{
    DrumPattern p;
    const auto row = [&p] (Voice v, const char* steps) { p.hits[(std::size_t) v] = drumRow (steps); };
    switch (index)
    {
        case 0:
            row (bassDrum, "x.....x.x......."); row (rimshot, "....x.......x..."); row (hiHat, "x.x.x.x.x.x.x.x."); row (metallicBeat, "..x...x...x...x."); row (maracas, "xxxxxxxxxxxxxxxx");
            p.accents = drumRow ("x.......x.......");
            break;
        case 1:
            row (bassDrum, "x...x...x...x..."); row (clap, "....x.......x..."); row (hiHat, "..x...x...x...x."); row (cowbell, "x..x..x...x..x..");
            p.accents = drumRow ("....x.......x...");
            break;
        case 2:
            row (bassDrum, "x.........x....."); row (snare, "........x......."); row (hiHat, "x.xxx.xxx.xxx.xx"); row (lowConga, "...x..x......x..");
            p.accents = drumRow ("x.......x.......");
            break;
        case 3:
            row (bassDrum, "x..x......x....."); row (highBongo, "..x..x....x..x.."); row (lowBongo, "...x....x......x"); row (claves, "x..x..x...x.x..."); row (maracas, "x.xxx.xxx.xxx.xx");
            break;
        default: break;
    }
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
    const int backbeat = chance (60) ? snare : chance (50) ? rimshot : clap, keeper = chance (60) ? hiHat : maracas;
    std::array<bool, numVoices> joins {}; // percussion comes in at random, so patterns differ in who plays as well as when
    for (int v = 0; v < numVoices; ++v)
        joins[(std::size_t) v] = v != longGuiro && chance (25);
    for (int step = 0; step < length; ++step)
    {
        const int beat = step / stepsPerQuarter, within = step % stepsPerQuarter;
        const auto put = [&p, step] (int v) { p.hits[(std::size_t) v] |= std::uint64_t { 1 } << step; };
        for (int v = 0; v < numVoices; ++v)
        {
            int percent = joins[(std::size_t) v] ? (within == 0 ? 20 : 16) : 0;
            if (v == bassDrum) percent = within == 0 ? (beat % 2 == 0 ? 95 : 35) : 15;
            else if (v == backbeat) percent = within == 0 && beat % 2 == 1 ? 95 : 6;
            else if (v == keeper) percent = within == 0 || within * 2 == stepsPerQuarter ? 90 : 45;
            else if (v == cymbal) percent = step == 0 ? 50 : 2;
            if (chance (percent))
                put (v);
        }
        if (chance (within == 0 ? 35 : 5))
            p.accents |= std::uint64_t { 1 } << step;
    }
    return p;
}
} // namespace omega::rd78
