#pragma once

#include <Plugin/KnobSpec.h>

#include <algorithm>
#include <cmath>

namespace omega::volcakick
{
inline constexpr int numSequences = 16, stepCount = 64;

// The knobs, the first ten of them those the sequence remembers for each step.
enum Knob
{
    colour, pulse, attack, decay, drive, tone, pitch, bend, bendTime, accent, numMotionKnobs,
    tempo = numMotionKnobs, swing, volume, numKnobs
};
inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    { "colour",  "Pulse Colour",   0.0f, 1.0f, 0.5f,  false, omega::Display::percent },
    { "pulse",   "Pulse Level",    0.0f, 1.0f, 0.4f,  false, omega::Display::percent },
    { "attack",  "Amp Attack",     0.0f, 1.0f, 0.0f,  false, omega::Display::percent },
    { "decay",   "Amp Decay",      0.0f, 1.0f, 0.5f,  false, omega::Display::percent },
    { "drive",   "Drive",          0.0f, 1.0f, 0.2f,  false, omega::Display::percent },
    { "tone",    "Tone",           0.0f, 1.0f, 0.7f,  false, omega::Display::percent },
    { "pitch",   "Resonator Pitch", 0.0f, 1.0f, 1.0f / 3.0f, false, omega::Display::percent }, // with words of its own
    { "bend",    "Resonator Bend", 0.0f, 1.0f, 0.5f,  false, omega::Display::percent },
    { "time",    "Resonator Time", 0.0f, 1.0f, 0.3f,  false, omega::Display::percent },
    { "accent",  "Accent",         0.0f, 1.0f, 0.5f,  false, omega::Display::percent },
    { "tempo",   "Tempo",         10.0f, 600.0f, 120.0f, true, omega::Display::bpm },
    { "swing",   "Swing",         -0.5f, 0.75f, 0.0f, false, omega::Display::percent },
    { "volume",  "Volume",         0.0f, 1.0f, 0.5f,  false, omega::Display::percent },
};

// What a step holds beside its note: rows of the DrumSequencer. The slide and the accent are the note's own.
enum Row { stepRow, reverseRow, numRows };

// ROLL: how many times the kick is struck in a step, whatever is written on it. 0 is off.
inline constexpr int numRolls = 7;
inline constexpr double strikesPerStep[numRolls] = { 0.0, 0.25, 0.5, 1.0, 4.0 / 3.0, 2.0, 3.0 };
inline constexpr const char* rollNames[numRolls] = { "Off", "1/4", "1/2", "1/1", "4/3", "2/1", "3/1" };

// What the sixteen keys do for as long as they are held down after TOUCH FX: a bit for each, the first six the rolls.
enum Effect { octaveFx = 6, twoOctavesFx, sustainFx, randomFx, noMotionFx, loopFx, accentFx, slideFx, reverseFx, muteFx, numEffects };

// ---- What the knobs mean
inline float semitonesOf (float knob) noexcept { return 36.0f * knob; } // up from the key; fully left the first key is the lowest A
inline double attackSeconds (float knob) noexcept { return 0.0012 * std::pow (350.0, (double) knob); }
inline double decaySeconds (float knob) noexcept { return 0.035 * std::pow (130.0, (double) knob); }
inline double fallSeconds (float knob) noexcept { return 0.004 * std::pow (300.0, (double) knob); } // of the bend
inline double bendOctaves (float knob) noexcept { return 6.0 * (double) (knob * knob); }
inline double colourHertz (float knob) noexcept { return 180.0 * std::pow (60.0, (double) knob); }
inline double toneHertz (float knob) noexcept { return 150.0 * std::pow (100.0, (double) knob); }
} // namespace omega::volcakick
