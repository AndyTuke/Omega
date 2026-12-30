#pragma once

#include <Plugin/KnobSpec.h>

#include <algorithm>
#include <array>

namespace omega::volcasample
{
inline constexpr int numParts = 10, numPlaces = 100, numSequences = 10, numSongs = 6, numSongPlaces = 16;
inline constexpr int numKeys = 16, numPages = 4, stepCount = numKeys * numPages; // the sixteen keys are a page of the steps at a time

// The knobs in the panel's grey field. Every part has all of them, in every sequence, and each can be recorded step by step.
enum PartKnob { start, length, hiCut, speed, pitchAmount, pitchAttack, pitchDecay, level, pan, ampAttack, ampDecay, numPartKnobs };
enum PartSwitch { loop, reverse, reverb, motion, numPartSwitches };
struct PartKnobSpec
{
    const char *id, *name;
    float min, max, initially;
    constexpr float toShare (float value) const { return (std::clamp (value, min, max) - min) / (max - min); }
    constexpr float fromShare (float share) const { return min + share * (max - min); }
};
inline constexpr PartKnobSpec partKnobs[numPartKnobs] =
{
    { "Start",       "Start Point",    0.0f,   0.9f, 0.0f },
    { "Length",      "Length",         0.01f,  1.0f, 1.0f },
    { "HiCut",       "Hi Cut",         0.0f,   1.0f, 1.0f },
    { "Speed",       "Speed",        -48.0f,  48.0f, 0.0f }, // semitones
    { "PitchAmount", "Pitch EG Int",  -1.0f,   1.0f, 0.0f },
    { "PitchAttack", "Pitch Attack",   0.0f,   1.0f, 0.0f },
    { "PitchDecay",  "Pitch Decay",    0.0f,   1.0f, 0.5f },
    { "Level",       "Level",          0.0f,   1.0f, 1.0f },
    { "Pan",         "Pan",           -1.0f,   1.0f, 0.0f },
    { "AmpAttack",   "Amp Attack",     0.0f,   1.0f, 0.0f },
    { "AmpDecay",    "Amp Decay",      0.0f,   1.0f, 1.0f },
};
struct PartSwitchSpec { const char *id, *name; bool initially; };
inline constexpr PartSwitchSpec partSwitches[numPartSwitches] =
{
    { "Loop", "Loop", false }, { "Reverse", "Reverse", false }, { "Reverb", "Reverb", false }, { "Motion", "Motion Sequence", true },
};

// The knobs outside it, one of each for the whole instrument.
enum Knob { bass, treble, tempo, swing, reverbMix, volume, numKnobs };
inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    { "bass",      "Isolator Bass",   -1.0f, 1.0f, 0.0f, false, omega::Display::bipolarPercent },
    { "treble",    "Isolator Treble", -1.0f, 1.0f, 0.0f, false, omega::Display::bipolarPercent },
    { "tempo",     "Tempo",           10.0f, 600.0f, 120.0f, true, omega::Display::bpm },
    { "swing",     "Swing",           -1.0f, 1.0f, 0.0f, false, omega::Display::bipolarPercent },
    { "reverbMix", "Reverb Mix",       0.0f, 1.0f, 0.4f, false, omega::Display::percent },
    { "volume",    "Volume",           0.0f, 1.0f, 0.5f, false, omega::Display::percent },
};

// The machine's own rate. Everything but the isolator, which is analogue, works at it.
inline constexpr double machineRate = 31250.0;
} // namespace omega::volcasample
