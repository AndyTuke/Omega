#pragma once

#include "Audio/BmxParams.h"

#include <Sequencer/DrumSequencer.h>

#include <algorithm>
#include <array>
#include <cstdint>

namespace omega::bmx
{
static_assert (numVoices <= DrumPattern::maxVoices);

// Each pad has its own strength, as on the original. A soft hit is half velocity below that; a pad played by hand is
// recorded as soft when it is nearer that than a full hit.
enum class Loudness { off, soft, loud };
inline constexpr float softVelocity = 0.5f, softBelow = 0.75f;

// The other two pads of its card: only one of the three can be on a step.
constexpr std::uint32_t sharingACardWith (int voice) noexcept
{
    return (0b111u << (padsPerCard * cardOf (voice))) & ~(1u << voice);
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
            if ((sharingACardWith (voice) >> other & 1u) != 0)
                s.setHit (pattern, other, step, false);
    s.setHit (pattern, voice, step, loudness != Loudness::off, loudness == Loudness::soft);
}

// ---- Patterns made up on the spot

inline std::uint32_t nextRandom (std::uint32_t& state) noexcept
{
    state ^= state << 13; state ^= state >> 17; state ^= state << 5;
    return state >> 8;
}

// AUTOFILL, step `at` of `length`: the pattern's bass goes on, and a run from the snare down the six toms, busier towards
// its end, takes the place of the rest.
inline DrumSequencer::Hits fillHits (DrumSequencer::Hits from, int at, int length, std::uint32_t& dice) noexcept
{
    constexpr Voice run[] = { snare3, tom1, tom2, tom3, tom4, tom5, tom6 };
    constexpr int places = (int) std::size (run);
    from.voices &= 1u << bass1 | 1u << bass2 | 1u << bass3;
    if (at == 0 || (int) (nextRandom (dice) % 100) < 55 + 40 * at / std::max (1, length - 1))
    {
        const auto which = 1u << run[std::min (places - 1, (places * at + (int) (nextRandom (dice) % 5)) / length)];
        from.voices |= which;
        if (at > 0 && nextRandom (dice) % 100 < 25)
            from.soft |= which;
    }
    from.soft &= from.voices;
    return from;
}

// RANDOM: new steps for one pad, on the places it is likely to play. The other cards stay as they are.
inline void randomiseVoice (DrumSequencer& s, int pattern, int voice, std::uint32_t& dice) noexcept
{
    const auto p = s.pattern (pattern);
    const auto chance = [&dice] (int percent) { return (int) (nextRandom (dice) % 100) < percent; };
    for (int step = 0; step < p.length; ++step)
    {
        const int beat = step / p.stepsPerQuarter, within = step % p.stepsPerQuarter;
        const bool onBeat = within == 0, offBeat = 2 * within == p.stepsPerQuarter;
        int percent = onBeat ? 22 : 16;
        switch (voice)
        {
            case bass3:       percent = onBeat ? (beat % 2 == 0 ? 95 : 30) : offBeat ? 30 : 12; break;
            case snare3:
            case claps:       percent = onBeat ? (beat % 2 == 1 ? 95 : 0) : 7; break;
            case closedHat:   percent = onBeat || offBeat ? 92 : 45; break;
            case openHat:     percent = offBeat ? 25 : 3; break;
            case crash:       percent = step == 0 ? 80 : 1; break;
            case ride2:
            case shaker2:
            case tambourine2: percent = onBeat || offBeat ? 75 : 25; break;
            default: break;
        }
        setStep (s, pattern, voice, step, ! chance (percent) ? Loudness::off : ! onBeat && chance (40) ? Loudness::soft : Loudness::loud);
    }
}

// ---- What a new instrument starts with: our own beats, one style each, then empty patterns.

struct Beat
{
    const char* name;
    DrumPattern pattern;
};

namespace detail
{
struct Line { Card card; const char* steps; }; // 1, 2 and 3 are the card's pads from the top; a, b and c the same, soft

template <std::size_t N>
constexpr DrumPattern beat (int length, int stepsPerQuarter, const Line (&lines)[N])
{
    DrumPattern p;
    p.length = length;
    p.stepsPerQuarter = stepsPerQuarter;
    for (const auto& line : lines)
        for (int i = 0; line.steps[i] != 0; ++i)
        {
            const char c = line.steps[i];
            const bool soft = c >= 'a' && c <= 'c';
            if (! soft && (c < '1' || c > '3'))
                continue;
            const auto voice = (std::size_t) (line.card * padsPerCard + (soft ? c - 'a' : c - '1'));
            p.hits[voice] |= std::uint64_t { 1 } << i;
            if (soft)
                p.soft[voice] |= std::uint64_t { 1 } << i;
        }
    return p;
}
} // namespace detail

inline constexpr std::array<Beat, 16> beats {{
    { "Block Party", detail::beat (32, 4, {
        { bassCard,   "3..2..3...3.....3..2..3..3....2." },
        { snareCard,  "....3.......3..1....3..1....3..." },
        { hatCard,    "2.1.2.1.2.1.2.1.2.1.2.1.2.1.3..." } }) },
    { "Two Mics", detail::beat (16, 4, {
        { bassCard,   "3......3..3....." },
        { snareCard,  "....3.......3..." },
        { hatCard,    "1.1.1.1.1.1.1.3." },
        { perc2Card,  "............3..." } }) },
    { "Electro", detail::beat (32, 4, {
        { bassCard,   "3..3..3...3..3..3..3..3...3.33.." },
        { snareCard,  "....3.......3.......3.......3..1" },
        { hatCard,    "21112111211121132111211121112113" },
        { perc2Card,  "....3.......3.......3.....3.3..." },
        { perc1Card,  "......3..3............3..3......" } }) },
    { "Synth Pop", detail::beat (16, 4, {
        { bassCard,   "3...3...3...3..." },
        { snareCard,  "....3.......3..." },
        { hatCard,    "..2...2...2...2." },
        { perc1Card,  "1.2.1.2.1.2.1.2." } }) },
    { "Dance Floor", detail::beat (32, 4, {
        { bassCard,   "3...3...3...3...3...3...3...3.2." },
        { snareCard,  "....3.......3.......3.......3..." },
        { hatCard,    "1.3.1.3.1.3.1.3.1.3.1.3.1.3.1.3." },
        { perc2Card,  "1121112111211121112111211121112." },
        { toms1Card,  "...........................3.2.1" } }) },
    { "Big Room", detail::beat (32, 4, {
        { bassCard,   "3.........3.....3..3......3....." },
        { snareCard,  "........3...............3......." },
        { hatCard,    "2.1.1.1.2.1.1.1.2.1.1.1.2.1.1.1." },
        { cymbalCard, "3..............................." } }) },
    { "Six Toms", detail::beat (32, 4, {
        { bassCard,   "3...3...3...3...3...3...3...3..." },
        { snareCard,  "....3.......3.......3.......3..." },
        { toms2Card,  "..3..3....2..2....3..3......1123" },
        { toms1Card,  "......3.......2.......3.1.23...." } }) },
    { "Shuffle", detail::beat (24, 6, {
        { bassCard,   "3.........3.3........2.." },
        { snareCard,  "......3...........3....." },
        { hatCard,    "2...1.2...1.2...1.2...3." } }) },
    { "Ride Out", detail::beat (32, 4, {
        { bassCard,   "3.....3.3.......3..3..3.3......." },
        { snareCard,  "....3..1.1..3.......3..1.1..3..." },
        { cymbalCard, "2.1.2.1.2.1.2.1.2.1.2.1.2.1.2.1." } }) },
    { "Slow Burn", detail::beat (32, 4, {
        { bassCard,   "3..2..3.........3..2..3.......3." },
        { perc1Card,  "....3.......3.......3.......3..." },
        { hatCard,    "1.a.1.a.1.a.1.a.1.a.1.a.1.a.3..." },
        { perc2Card,  "1.2.1.2.1.2.3.2.1.2.1.2.1.2.3.2." } }) },
    { "New Wave", detail::beat (16, 4, {
        { bassCard,   "3.3.....3.3....." },
        { snareCard,  "....3.......3..." },
        { hatCard,    "2121212121212121" },
        { perc1Card,  "....2.......2..." } }) },
    { "Go Go", detail::beat (32, 4, {
        { bassCard,   "3..3..3...3.3...3..3..3...3....." },
        { snareCard,  "....3..1..1.3..1....3..1..1.3..." },
        { hatCard,    "2.1.2..12.1.2..12.1.2..12.1.2.3." },
        { toms1Card,  "......3...2.........1.3...2....." },
        { perc1Card,  "2..2..2...2.2...2..2..2...2.2..." } }) },
    { "Triplet Rap", detail::beat (24, 3, {
        { bassCard,   "3..3.33..3..3..3.33..3.2" },
        { snareCard,  "...3.....3.....3.....3.." },
        { hatCard,    "1.11.11.11.11.11.11.11.3" } }) },
    { "Marching", detail::beat (16, 4, {
        { bassCard,   "3.......3......." },
        { snareCard,  "3.113.1.3.113123" },
        { cymbalCard, "3..............." } }) },
    { "Fill, Toms", detail::beat (16, 4, {
        { bassCard,   "3...3...3...3..." },
        { snareCard,  "3.33............" },
        { toms1Card,  "....11.22.33...." },
        { toms2Card,  "............1223" } }) },
    { "Fill, Snare", detail::beat (16, 4, {
        { bassCard,   "3.......3......." },
        { snareCard,  "1.1.1.1.2.2.3333" },
        { hatCard,    "2...2...2...2..." } }) },
}};

inline DrumPattern startingPattern (int index) noexcept
{
    return index < (int) beats.size() ? beats[(std::size_t) index].pattern : DrumPattern();
}
} // namespace omega::bmx
