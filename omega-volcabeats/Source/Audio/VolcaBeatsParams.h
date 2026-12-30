#pragma once

#include <Plugin/KnobSpec.h>

#include <algorithm>
#include <cmath>

namespace omega::volcabeats
{
enum Part { kick, snare, loTom, hiTom, closedHat, openHat, clap, claves, agogo, crash, numParts };
inline constexpr const char* partNames[numParts] = { "Kick", "Snare", "Lo Tom", "Hi Tom", "Closed Hat", "Open Hat", "Clap", "Claves", "Agogo", "Crash" };
inline constexpr int numRecorded = numParts - clap; // the last four are recordings, and have a speed

inline constexpr int numSequences = 8, numKeys = 16, stepCount = 64;

// The knobs that glide. The levels are the parts' in their order: PART LEVEL is the chosen one's.
enum Knob
{
    click, kickPitch, kickDecay, snappy, snarePitch, snareDecay, hiPitch, loPitch, tomDecay, closedDecay, openDecay, grain,
    tempo, volume, firstLevel, lastLevel = firstLevel + 9, numKnobs
};
inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    { "click",       "Kick Click",       0.0f, 1.0f, 0.4f,  false, omega::Display::percent },
    { "kickPitch",   "Kick Pitch",       0.0f, 1.0f, 0.3f,  false, omega::Display::percent },
    { "kickDecay",   "Kick Decay",       0.0f, 1.0f, 0.5f,  false, omega::Display::percent },
    { "snappy",      "Snare Snappy",     0.0f, 1.0f, 0.6f,  false, omega::Display::percent },
    { "snarePitch",  "Snare Pitch",      0.0f, 1.0f, 0.4f,  false, omega::Display::percent },
    { "snareDecay",  "Snare Decay",      0.0f, 1.0f, 0.45f, false, omega::Display::percent },
    { "hiPitch",     "Tom Hi Pitch",     0.0f, 1.0f, 0.5f,  false, omega::Display::percent },
    { "loPitch",     "Tom Lo Pitch",     0.0f, 1.0f, 0.4f,  false, omega::Display::percent },
    { "tomDecay",    "Tom Decay",        0.0f, 1.0f, 0.45f, false, omega::Display::percent },
    { "closedDecay", "Hat Closed Decay", 0.0f, 1.0f, 0.35f, false, omega::Display::percent },
    { "openDecay",   "Hat Open Decay",   0.0f, 1.0f, 0.5f,  false, omega::Display::percent },
    { "grain",       "Hat Grain",        0.0f, 1.0f, 0.7f,  false, omega::Display::percent },
    { "tempo",       "Tempo",           10.0f, 600.0f, 120.0f, true, omega::Display::bpm },
    { "volume",      "Volume",           0.0f, 1.0f, 0.42f, false, omega::Display::percent },
    { "p1Level",     "Kick Level",       0.0f, 1.0f, 0.8f,  false, omega::Display::percent },
    { "p2Level",     "Snare Level",      0.0f, 1.0f, 0.75f, false, omega::Display::percent },
    { "p3Level",     "Lo Tom Level",     0.0f, 1.0f, 0.7f,  false, omega::Display::percent },
    { "p4Level",     "Hi Tom Level",     0.0f, 1.0f, 0.7f,  false, omega::Display::percent },
    { "p5Level",     "Closed Hat Level", 0.0f, 1.0f, 0.6f,  false, omega::Display::percent },
    { "p6Level",     "Open Hat Level",   0.0f, 1.0f, 0.6f,  false, omega::Display::percent },
    { "p7Level",     "Clap Level",       0.0f, 1.0f, 0.7f,  false, omega::Display::percent },
    { "p8Level",     "Claves Level",     0.0f, 1.0f, 0.6f,  false, omega::Display::percent },
    { "p9Level",     "Agogo Level",      0.0f, 1.0f, 0.6f,  false, omega::Display::percent },
    { "p10Level",    "Crash Level",      0.0f, 1.0f, 0.6f,  false, omega::Display::percent },
};

// The three the sequence remembers for each step. Each part has a stutter of its own, and there is one more for all of them.
enum MotionKnob { stutterTime, stutterDepth, speed, numMotionKnobs };
inline constexpr int allParts = numParts, numStutters = numParts + 1;

inline float stutterSeconds (float knob) noexcept { return 0.012f * std::pow (60.0f, knob); }                  // from a roll to an echo
inline float stutterKeeps (float knob) noexcept { return knob <= 0.0f ? 0.0f : 0.985f * std::pow (knob, 0.4f); } // how loud each hit is after the one before
inline constexpr float speedRange = 24.0f;                                                                      // semitones either way
inline float speedOf (float knob) noexcept { return std::exp2 ((2.0f * knob - 1.0f) * speedRange / 12.0f); }    // half way up: as recorded
} // namespace omega::volcabeats
