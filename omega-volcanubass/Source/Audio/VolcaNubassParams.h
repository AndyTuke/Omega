#pragma once

#include <Plugin/KnobSpec.h>

#include <algorithm>
#include <cmath>

namespace omega::volcanubass
{
inline constexpr int numSequences = 16, stepCount = 64;

// The knobs, the first eleven of them those the sequence remembers for each step.
enum Knob
{
    pitch, saturation, level, cutoff, peak, attack, decay, egInt, accent, lfoRate, lfoInt, numMotionKnobs,
    tempo = numMotionKnobs, swing, volume, drive, tone, numKnobs
};
inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    { "pitch",      "Pitch",      0.0f, 1.0f, 0.5f,  false, omega::Display::percent }, // with words of its own
    { "saturation", "Saturation", 0.0f, 1.0f, 0.4f,  false, omega::Display::percent },
    { "level",      "Sub Level",  0.0f, 1.0f, 0.5f,  false, omega::Display::percent },
    { "cutoff",     "Cutoff",     0.0f, 1.0f, 0.4f,  false, omega::Display::percent },
    { "peak",       "Peak",       0.0f, 1.0f, 0.5f,  false, omega::Display::percent },
    { "attack",     "Attack",     0.0f, 1.0f, 0.0f,  false, omega::Display::percent },
    { "decay",      "Decay",      0.0f, 1.0f, 0.4f,  false, omega::Display::percent },
    { "egInt",      "EG Int",     0.0f, 1.0f, 0.5f,  false, omega::Display::percent },
    { "accent",     "Accent",     0.0f, 1.0f, 0.5f,  false, omega::Display::percent },
    { "lfoRate",    "LFO Rate",   0.0f, 1.0f, 0.4f,  false, omega::Display::percent },
    { "lfoInt",     "LFO Int",    0.0f, 1.0f, 0.0f,  false, omega::Display::percent },
    { "tempo",      "Tempo",     10.0f, 600.0f, 120.0f, true, omega::Display::bpm },
    { "swing",      "Swing",      0.0f, 0.75f, 0.0f, false, omega::Display::percent },
    { "volume",     "Volume",     0.0f, 1.0f, 0.5f,  false, omega::Display::percent },
    { "drive",      "Drive",      0.0f, 1.0f, 0.15f, false, omega::Display::percent },
    { "tone",       "Tone",       0.0f, 1.0f, 0.7f,  false, omega::Display::percent },
};

// What a step holds beside its note: rows of the DrumSequencer after the one that switches the steps on.
// TRANSPOSE is up one octave or two, an accent is full or half, a slide long or short.
enum Row { stepRow, octaveRow, twoOctavesRow, fullAccentRow, halfAccentRow, longSlideRow, shortSlideRow, numRows };

// ---- What the knobs mean
inline float semitonesOf (float knob) noexcept { return 24.0f * knob - 12.0f; }
inline double attackSeconds (float knob) noexcept { return 0.0012 * std::pow (1500.0, (double) knob); }
inline double decaySeconds (float knob) noexcept { return 0.04 * std::pow (120.0, (double) knob); }
inline double lfoHertz (float knob) noexcept { return 0.08 * std::pow (500.0, (double) knob); }
inline double cornerHertz (float knob) noexcept { return 45.0 * std::exp2 (7.2 * (double) knob); } // to 6.6 kHz
inline float toneHertz (float knob) noexcept { return 500.0f * std::pow (32.0f, knob); }
inline constexpr double slideSeconds[2] = { 0.05, 0.2 }; // short and long
} // namespace omega::volcanubass
