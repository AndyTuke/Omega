#pragma once

#include "Sequencer/OxiOnePattern.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace omega::oxione
{
// What a pattern's lanes, LFOs and inputs may move while it plays.
enum class ModTo
{
    none, velocity, pitch, octave, gate, chance, repeats, glide, chordType, voicing, spread, strum, arpOctaves, arpGate, density, newPitch, newRhythm,
    wVelocity, wOctave, wGate, wRepeats, wTrig, wNote, wRetrigger, drums, count
};
struct ModInfo { const char* name; float full; }; // how far the whole of a source moves it
inline constexpr std::array<ModInfo, (size_t) ModTo::count> modInfos { {
    { "Off", 0 },     { "Vel", 127 },  { "Pitch", 24 }, { "Oct", 4 },     { "Gate", 100 },  { "Trig%", 100 }, { "Rept", 8 },    { "CVGld", 100 }, { "ChTyp", 16 },
    { "Voic", 6 },    { "Sprd", 6 },   { "Strm", 100 }, { "ArpOc", 7 },   { "ArpGt", 100 }, { "Dens", 8 },    { "NewPt", 8 },   { "NewRh", 8 },   { "R.Vel", 100 },
    { "R.Oct", 100 }, { "R.Gat", 100 }, { "R.Rpt", 100 }, { "R.Trg", 100 }, { "R.Nte", 100 }, { "R.Ret", 100 }, { "Drum%", 100 },
} };

// Everything that moves something, added up: one number for each destination.
struct Moved
{
    std::array<float, (size_t) ModTo::count> by {};
    void add (int to, float amount) noexcept { if (to > 0 && to < (int) ModTo::count) by[(size_t) to] += amount; }
    int of (ModTo to) const noexcept { return (int) std::lround (std::clamp (by[(size_t) to], -1.0f, 1.0f) * modInfos[(size_t) to].full); }
    int on (ModTo to, int value, int low, int high) const noexcept { return std::clamp (value + of (to), low, high); }
};

namespace waves
{
enum : int { triangle, square, steps, ramp, fall, sine, line, gated, noise, firstOwn, count = firstOwn + 14 };
inline constexpr const char* names[count] = { "Tri", "Squr", "S_H", "Ramp", "Fall", "Sine", "Line", "Gate", "Nois", "Wav1", "Wav2", "Wav3", "Wav4", "Wav5", "Wav6", "Wav7",
                                              "Wav8", "Wav9", "Wav10", "Wav11", "Wav12", "Wav13", "Wav14" };
// -1 to 1, so far through so many cycles.
inline float at (int wave, double cycles, int voiceLuck) noexcept
{
    const double whole = std::floor (cycles);
    const float p = (float) (cycles - whole);
    const auto n = (std::int64_t) whole;
    const auto random = [voiceLuck] (std::int64_t i) { return luck (i, voiceLuck, 111) * 2.0f - 1.0f; };
    constexpr float turn = 6.2831853f;
    switch (wave)
    {
        case triangle: return p < 0.25f ? 4.0f * p : p < 0.75f ? 2.0f - 4.0f * p : 4.0f * p - 4.0f;
        case square:   return p < 0.5f ? 1.0f : -1.0f;
        case steps:    return random (n);
        case ramp:     return 2.0f * p - 1.0f;
        case fall:     return 1.0f - 2.0f * p;
        case sine:     return std::sin (turn * p);
        case line:     return random (n) + (random (n + 1) - random (n)) * p; // from one random level to the next
        case gated:    return luck (n * 4 + (int) (p * 4.0f), voiceLuck, 112) < 0.5f ? 1.0f : -1.0f;
        case noise:    return random (n * 32 + (int) (p * 32.0f));
        default: break;
    }
    // Our own: seven of two sines, and seven of eight steps.
    const int own = std::clamp (wave - firstOwn, 0, 13);
    if (own < 7)
        return 0.62f * std::sin (turn * p) + 0.38f * std::sin (turn * p * (float) (own + 2));
    constexpr const char* stairs[7] = { "02468642", "80604020", "08172635", "88008040", "01358530", "84218421", "80888008" };
    return (float) (stairs[own - 7][std::min (7, (int) (p * 8.0f))] - '0') / 4.0f - 1.0f;
}
} // namespace waves

// A lane at a place in the song, -1 to 1: its step's value and the offset, perhaps by luck, perhaps sliding from the step before.
// passed: beats since the pattern began. first, length: the line's, for a lane that is linked to it.
inline float valueOf (const ModLane& lane, double passed, int first, int length, int voiceLuck, int* stepOut = nullptr) noexcept
{
    if (lane.linked == 0)
    {
        first = std::min<int> (lane.init, maxSteps - 1);
        length = std::clamp (lane.end - first + 1, 1, maxSteps - first);
    }
    const double at = std::max (0.0, passed) / divisions[std::min<size_t> (lane.division, numDivisions - 1)].beats + 1.0e-6, whole = std::floor (at);
    const auto n = (std::int64_t) whole;
    const auto step = [&] (std::int64_t k)
    {
        const float own = (float) lane.steps[(size_t) (first + (int) (k % length))] + (float) lane.offset;
        return std::clamp (own + (luck (k, voiceLuck, 113) * 2.0f - 1.0f) * (float) lane.random, -100.0f, 100.0f) * 0.01f;
    };
    if (stepOut != nullptr)
        *stepOut = first + (int) (n % length);
    const float now = step (n);
    if (lane.smooth == 0 || n == 0)
        return now;
    const float was = step (n - 1), through = std::min (1.0f, (float) (at - whole) * 100.0f / (float) lane.smooth);
    return was + (now - was) * through;
}

// An LFO, -1 to 1. Its rate is a division of the song, or its own speed. since: beats from the last step, for one that starts over.
inline float valueOf (const Lfo& lfo, double passed, double since, double tempo, int voiceLuck) noexcept
{
    const double beats = lfo.retrigger != 0 ? since : passed;
    const int rate = lfo.rate;
    const double cycles = rate < 0 ? beats / (divisions[(size_t) std::clamp (rate + numDivisions, 0, numDivisions - 1)].beats * 4.0)
                                   : beats * 60.0 / tempo * 0.02 * std::pow (1000.0, rate * 0.01); // 0.02 to 20 a second
    return std::clamp ((waves::at (lfo.wave, std::max (0.0, cycles) + lfo.phase * 0.01, voiceLuck) * (float) lfo.amount + (float) lfo.offset) * 0.01f, -1.0f, 1.0f);
}

// What a value is on its way out: a controller within its limits, the wheel both ways, or pressure.
namespace send
{
enum : int { nothing = 0, firstController = 1, bend = firstController + 120, pressure, count };
inline int valueFor (int to, float v, int low, int high) noexcept
{
    if (to == bend)
        return std::clamp ((int) std::lround (v * 8192.0f) + 8192, 0, 16383);
    return std::clamp ((int) std::lround (v * 127.0f), std::min (low, high), std::max (low, high));
}
inline constexpr int centre = 8192; // of the wheel
} // namespace send

// One of a sequencer's ten sources, its lanes and then its LFOs, -1 to 1; a muted lane gives nothing.
struct ModTime { double passed = 0.0, since = 0.0, tempo = 120.0; };
inline float sourceValue (const Pattern& p, int source, const ModTime& t, int sequencer) noexcept
{
    const int voiceLuck = 200 + sequencer * numModSources + source;
    if (source >= numModLanes)
        return valueOf (p.lfos[(size_t) (source - numModLanes)], t.passed, t.since, t.tempo, voiceLuck);
    const auto& lane = p.mods[(size_t) source];
    return lane.muted != 0 ? 0.0f : valueOf (lane, t.passed, p.tracks[0].first(), p.tracks[0].length(), voiceLuck);
}
inline void addSources (Moved& moved, const Pattern& p, const ModTime& t, int sequencer) noexcept
{
    for (int i = 0; i < numModLanes; ++i)
        if (const auto& lane = p.mods[(size_t) i]; (lane.to[0] | lane.to[1]) != 0 && lane.muted == 0)
        {
            const float v = sourceValue (p, i, t, sequencer);
            for (size_t k = 0; k < 2; ++k)
                moved.add (lane.to[k], v * (float) lane.amount[k] * 0.01f);
        }
    for (int i = 0; i < numLfos; ++i)
        if (const int to = p.lfos[(size_t) i].to; to != 0)
            moved.add (to, sourceValue (p, numModLanes + i, t, sequencer));
}
} // namespace omega::oxione
