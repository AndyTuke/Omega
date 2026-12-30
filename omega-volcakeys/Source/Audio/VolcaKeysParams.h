#pragma once

#include <Plugin/KnobSpec.h>

#include <algorithm>
#include <cmath>

namespace omega::volcakeys
{
inline constexpr int numOscillators = 3, numSequences = 8, stepCount = 64;

// The knobs, the first thirteen of them those the sequence remembers for each step: the clear ones, but for TEMPO.
enum Knob
{
    detune, portamento, pitchEg, cutoff, cutoffEg, lfoRate, lfoPitch, lfoCutoff, attack, decay, sustain, delayTime, feedback, numMotionKnobs,
    peak = numMotionKnobs, tempo, volume, numKnobs
};
inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    { "detune",     "Detune",         0.0f, 1.0f, 0.25f, false, omega::Display::percent },
    { "portamento", "Portamento",     0.0f, 1.0f, 0.0f,  false, omega::Display::percent },
    { "pitchEg",    "VCO EG Int",     0.0f, 1.0f, 0.0f,  false, omega::Display::percent },
    { "cutoff",     "Cutoff",         0.0f, 1.0f, 0.6f,  false, omega::Display::percent },
    { "cutoffEg",   "VCF EG Int",     0.0f, 1.0f, 0.3f,  false, omega::Display::percent },
    { "lfoRate",    "LFO Rate",       0.0f, 1.0f, 0.4f,  false, omega::Display::percent },
    { "lfoPitch",   "LFO Pitch Int",  0.0f, 1.0f, 0.0f,  false, omega::Display::percent },
    { "lfoCutoff",  "LFO Cutoff Int", 0.0f, 1.0f, 0.0f,  false, omega::Display::percent },
    { "attack",     "Attack",         0.0f, 1.0f, 0.0f,  false, omega::Display::percent },
    { "decay",      "Decay/Release",  0.0f, 1.0f, 0.5f,  false, omega::Display::percent },
    { "sustain",    "Sustain",        0.0f, 1.0f, 0.5f,  false, omega::Display::percent },
    { "delayTime",  "Delay Time",     0.0f, 1.0f, 0.55f, false, omega::Display::percent },
    { "feedback",   "Delay Feedback", 0.0f, 1.0f, 0.0f,  false, omega::Display::percent },
    { "peak",       "Peak",           0.0f, 1.0f, 0.3f,  false, omega::Display::percent },
    { "tempo",      "Tempo",         10.0f, 600.0f, 120.0f, true, omega::Display::bpm },
    { "volume",     "Volume",         0.0f, 1.0f, 0.5f,  false, omega::Display::percent },
};

// VOICE: what the three oscillators do.
enum Voicing { poly, unison, octaves, fifth, unisonRing, polyRing, numVoicings };
constexpr bool playsChords (int voicing) noexcept { return voicing == poly || voicing == polyRing; }
constexpr bool isRing (int voicing) noexcept { return voicing == unisonRing || voicing == polyRing; }
enum LfoWave { lfoSaw, lfoTriangle, lfoSquare, numLfoWaves };

constexpr int numFootages = 6, plainFootage = 2; // 32' to 1'; at 8' a note sounds at its own pitch
constexpr int lowestKey = 41;                    // F2, of the 27 on the panel

// ---- What the knobs mean
inline double detuneCents (float knob) noexcept { return 90.0 * (double) (knob * knob); }
inline double glideSeconds (float knob) noexcept { return knob <= 0.004f ? 0.0 : 0.01 * std::pow (150.0, (double) knob); }
inline double attackSeconds (float knob) noexcept { return 0.002 * std::pow (1500.0, (double) knob); }
inline double decaySeconds (float knob) noexcept { return 0.03 * std::pow (330.0, (double) knob); }
inline double lfoHertz (float knob) noexcept { return 0.08 * std::pow (500.0, (double) knob); }
inline double delaySeconds (float knob) noexcept { return 0.012 * std::pow (75.0, (double) knob); } // to 0.9 s
// TEMPO DELAY: the same knob in parts of a beat, eight of them.
inline double delayBeats (float knob) noexcept
{
    constexpr double beats[] = { 1.0 / 8.0, 1.0 / 6.0, 1.0 / 4.0, 1.0 / 3.0, 1.0 / 2.0, 2.0 / 3.0, 3.0 / 4.0, 1.0 };
    return beats[std::clamp ((int) (knob * 8.0f), 0, 7)];
}
} // namespace omega::volcakeys
