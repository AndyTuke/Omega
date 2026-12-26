#pragma once

#include "Sequencer/MiniPopsRhythms.h"

#include <Sequencer/DrumSequencer.h>

#include <array>
#include <cstdint>

namespace omega::minipops7
{
inline constexpr int numInstruments = 13;

struct Instrument
{
    const char* id;      // of its jacks and lights
    const char* shortName;
    const char* name;
    Voice voice;
    int otherVoice = -1; // the snare and the cymbal have a second voice
};

// The panel's INSTRUMENT knob, in order.
inline constexpr std::array<Instrument, numInstruments> instruments {{
    { "bassDrum",   "BD",  "Bass Drum",  bassDrum },
    { "snare",      "SD",  "Snare",      snare1, snare2 },
    { "cymbal",     "CY",  "Cymbal",     cymbal1, cymbal2 },
    { "lowBongo",   "LB",  "Low Bongo",  lowBongo },
    { "highBongo",  "SB",  "High Bongo", highBongo },
    { "conga",      "CO",  "Conga",      conga },
    { "claves",     "CL",  "Claves",     claves },
    { "cowbell",    "CB",  "Cowbell",    cowbell },
    { "hiHat",      "HH",  "Hi-Hat",     hiHat },
    { "rimshot",    "RS",  "Rimshot",    rimshot },
    { "quijada",    "QUI", "Quijada",    quijada },
    { "tambourine", "TAM", "Tambourine", tambourine },
    { "guiro",      "GUI", "Guiro",      guiro },
}};

// ---- The panel's step keys on the shared sequencer. Any thread.

// The steps an instrument plays on, whichever of its voices plays them.
inline std::uint64_t stepsOf (const DrumPattern& p, int instrument) noexcept
{
    const auto& i = instruments[(std::size_t) instrument];
    return p.hits[(std::size_t) i.voice] | (i.otherVoice < 0 ? 0 : p.hits[(std::size_t) i.otherVoice]);
}

inline void setStep (DrumSequencer& s, int pattern, int instrument, int step, bool on) noexcept
{
    const auto& i = instruments[(std::size_t) instrument];
    s.setHit (pattern, i.voice, step, on);
    if (i.otherVoice >= 0)
        s.setHit (pattern, i.otherVoice, step, false);
}

// The 32 patterns a new instrument starts with: one simple beat, eleven empty, then the original's 20 rhythms.
inline constexpr int numPatterns = DrumSequencer::numPatterns, firstRhythm = numPatterns - (int) rhythms.size();

// The panel's SCALE has no plain eighths, so a pattern in them is written out in sixteenths, on every second step.
inline DrumPattern inSixteenths (DrumPattern p) noexcept
{
    if (p.stepsPerQuarter != 2 || p.length * 2 > DrumSequencer::maxSteps)
        return p;
    p.stepsPerQuarter = 4;
    p.length *= 2;
    for (auto& row : p.hits)
    {
        std::uint64_t wide = 0;
        for (int step = 0; step < 32; ++step)
            wide |= (row >> step & 1) << (2 * step);
        row = wide;
    }
    return p;
}

inline DrumPattern startingPattern (int index) noexcept
{
    if (index >= firstRhythm)
        return inSixteenths (rhythms[(std::size_t) (index - firstRhythm)].pattern);
    DrumPattern p;
    if (index == 0)
    {
        p.hits[bassDrum] = drumRow ("x...x...x...x..x");
        p.hits[snare1]   = drumRow ("....x.......x...");
        p.hits[hiHat]    = drumRow ("x.xxx.x.x.xxx.x.");
        p.hits[rimshot]  = drumRow ("...x..x...x..x..");
        p.hits[guiro]    = drumRow ("..............x.");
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
    const auto chance = [&state] (int percent)
    {
        state ^= state << 13; state ^= state >> 17; state ^= state << 5;
        return (int) (state >> 8) % 100 < percent;
    };
    // Percussion joins in at random, so patterns differ in who plays as well as when.
    std::array<bool, numInstruments> plays {};
    for (int i = 0; i < numInstruments; ++i)
        plays[(std::size_t) i] = i == 0 || i == 1 || i == 8 || chance (30);
    for (int step = 0; step < length; ++step)
    {
        const int beat = step / stepsPerQuarter, within = step % stepsPerQuarter;
        const auto bit = std::uint64_t { 1 } << step;
        for (int i = 0; i < numInstruments; ++i)
        {
            int percent = within == 0 ? 22 : 16;
            if (i == 0) percent = within == 0 ? (beat % 2 == 0 ? 95 : 35) : 15;
            if (i == 1) percent = within == 0 ? (beat % 2 == 1 ? 95 : 0) : 7;
            if (i == 2) percent = step == 0 ? 60 : 2;
            if (i == 8) percent = within * 2 == stepsPerQuarter || within == 0 ? 90 : 45;
            if (i >= 10) percent = 9;
            if (chance (percent) && plays[(std::size_t) i])
                p.hits[(std::size_t) instruments[(std::size_t) i].voice] |= bit;
        }
    }
    return p;
}
} // namespace omega::minipops7
