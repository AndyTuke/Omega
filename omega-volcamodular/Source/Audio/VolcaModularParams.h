#pragma once

#include <Plugin/KnobSpec.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace omega::volcamodular
{
inline constexpr int numSequences = 16, stepCount = 64;
inline constexpr float zeroVoltNote = 60.0f; // of the pitch voltages, one volt an octave

// The knobs, the first ten of them those the sequence remembers for each step.
enum Knob
{
    ratio, modulation, fold, attack, release, shape, riseTime, cutoffOne, cutoffTwo, space, numMotionKnobs,
    tempo = numMotionKnobs, scaling, volume, tuning, numKnobs
};
inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    { "ratio",    "Source Ratio",    0.0f,  1.0f, 0.5f,  false, omega::Display::percent }, // with words of its own
    { "mod",      "Source Mod",      0.0f,  1.0f, 0.0f,  false, omega::Display::percent },
    { "fold",     "Source Fold",     0.0f,  1.0f, 0.2f,  false, omega::Display::percent },
    { "attack",   "Attack",          0.0f,  1.0f, 0.0f,  false, omega::Display::percent },
    { "release",  "Release",         0.0f,  1.0f, 0.5f,  false, omega::Display::percent },
    { "shape",    "Shape",           0.0f,  1.0f, 0.3f,  false, omega::Display::percent },
    { "time",     "Time",            0.0f,  1.0f, 0.5f,  false, omega::Display::percent },
    { "cutoff1",  "Cutoff 1",        0.0f,  1.0f, 0.8f,  false, omega::Display::percent },
    { "cutoff2",  "Cutoff 2",        0.0f,  1.0f, 0.8f,  false, omega::Display::percent },
    { "space",    "Space Out Amount", 0.0f, 1.0f, 0.25f, false, omega::Display::percent },
    { "tempo",    "Clock",          56.0f, 240.0f, 120.0f, true, omega::Display::bpm },
    { "scaling",  "Utility C",       0.0f,  1.0f, 0.0f,  false, omega::Display::percent },
    { "volume",   "Volume",          0.0f,  1.0f, 0.35f,  false, omega::Display::percent },
    { "tuning",   "Tuning",        -50.0f, 50.0f, 0.0f,  false, omega::Display::cents },
};

// ---- What the knobs mean

// The ratios are where the panel prints them.
inline constexpr int numRatios = 6;
inline constexpr float ratioPlaces[numRatios] = { 0.0f, 0.15f, 0.25f, 0.5f, 0.75f, 1.0f }, ratios[numRatios] = { 0.25f, 0.5f, 1.0f, 2.0f, 3.0f, 4.0f };
inline float along (const float (&from)[numRatios], const float (&to)[numRatios], float x) noexcept
{
    for (int i = 1; i < numRatios; ++i)
        if (x <= from[i] || i == numRatios - 1)
            return to[i - 1] + (to[i] - to[i - 1]) * std::clamp ((x - from[i - 1]) / (from[i] - from[i - 1]), 0.0f, 1.0f);
    return to[0];
}
inline float ratioOf (float knob) noexcept { return along (ratioPlaces, ratios, knob); }
inline float knobOfRatio (float wanted) noexcept { return along (ratios, ratioPlaces, wanted); }

inline double attackSeconds (float knob) noexcept { return 0.001 * std::pow (2000.0, (double) knob); }
inline double releaseSeconds (float knob) noexcept { return 0.008 * std::pow (750.0, (double) knob); }
inline double cycleSeconds (float knob) noexcept { return 0.002 * std::pow (5000.0, (double) knob); } // rise and fall together
inline float riseShare (float knob) noexcept { return 0.01f + 0.98f * knob; }
inline double openHertz (float knob) noexcept { return 80.0 * std::pow (220.0, (double) knob); } // of a gate that is wide open

// ---- The scales of the sixteen keys: each key a note of the scale, the fourth of them the tonic
struct KeyScale { const char* name; int count; int semitones[12]; };
inline constexpr KeyScale keyScales[] =
{
    { "Off", 12, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 } },
    { "Chromatic", 12, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 } },
    { "Major", 7, { 0, 2, 4, 5, 7, 9, 11 } },
    { "Minor", 7, { 0, 2, 3, 5, 7, 8, 10 } },
    { "Harmonic Minor", 7, { 0, 2, 3, 5, 7, 8, 11 } },
    { "Melodic Minor", 7, { 0, 2, 3, 5, 7, 9, 11 } },
    { "Dorian", 7, { 0, 2, 3, 5, 7, 9, 10 } },
    { "Phrygian", 7, { 0, 1, 3, 5, 7, 8, 10 } },
    { "Lydian", 7, { 0, 2, 4, 6, 7, 9, 11 } },
    { "Exotic 1", 7, { 0, 1, 3, 6, 7, 8, 11 } },
    { "Exotic 2", 6, { 0, 2, 4, 6, 8, 10 } },
    { "Japanese", 5, { 0, 1, 5, 7, 8 } },
    { "Minor Pentatonic", 5, { 0, 3, 5, 7, 10 } },
    { "Major Pentatonic", 5, { 0, 2, 4, 7, 9 } },
    { "Chromatic Reverse", 12, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 } },
};
inline constexpr int numKeyScales = (int) std::size (keyScales), reverseScale = numKeyScales - 1, tonicKey = 3, lowestTonic = 33; // A1

// The MIDI note of a key. With no scale the tonic changes nothing: the keys go up from A by semitones.
constexpr int noteOfScaleKey (int scale, int tonic, int key) noexcept
{
    if (scale <= 0 || scale >= numKeyScales)
        return lowestTonic + key;
    const auto& s = keyScales[scale];
    const int degree = scale == reverseScale ? tonicKey - key : key - tonicKey;
    const int octave = degree >= 0 ? degree / s.count : -((s.count - 1 - degree) / s.count);
    return lowestTonic + tonic + 12 * octave + s.semitones[degree - octave * s.count];
}
} // namespace omega::volcamodular
