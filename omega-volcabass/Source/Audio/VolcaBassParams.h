#pragma once

#include <Plugin/KnobSpec.h>

#include <algorithm>
#include <cmath>

namespace omega::volcabass
{
inline constexpr int numOscillators = 3, numSequences = 8, stepCount = 64;

// The knobs, the first eleven of them those the sequence remembers for each step.
enum Knob
{
    octave, peak, cutoff, lfoRate, lfoInt, pitch1, pitch2, pitch3, attack, decay, egInt, numMotionKnobs,
    tempo = numMotionKnobs, volume, slideTime, numKnobs
};
inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    { "octave",    "Octave",        0.0f, 1.0f, 0.3f,  false, omega::Display::percent }, // these two and PITCH have words of their own
    { "peak",      "Peak",          0.0f, 1.0f, 0.4f,  false, omega::Display::percent },
    { "cutoff",    "Cutoff",        0.0f, 1.0f, 0.55f, false, omega::Display::percent },
    { "lfoRate",   "LFO Rate",      0.0f, 1.0f, 0.4f,  false, omega::Display::percent },
    { "lfoInt",    "LFO Int",       0.0f, 1.0f, 0.0f,  false, omega::Display::percent },
    { "pitch1",    "VCO 1 Pitch",   0.0f, 1.0f, 0.5f,  false, omega::Display::percent },
    { "pitch2",    "VCO 2 Pitch",   0.0f, 1.0f, 0.5f,  false, omega::Display::percent },
    { "pitch3",    "VCO 3 Pitch",   0.0f, 1.0f, 0.5f,  false, omega::Display::percent },
    { "attack",    "Attack",        0.0f, 1.0f, 0.0f,  false, omega::Display::percent },
    { "decay",     "Decay/Release", 0.0f, 1.0f, 0.45f, false, omega::Display::percent },
    { "egInt",     "Cutoff EG Int", 0.0f, 1.0f, 0.35f, false, omega::Display::percent },
    { "tempo",     "Tempo",        10.0f, 600.0f, 120.0f, true, omega::Display::bpm },
    { "volume",    "Volume",        0.0f, 1.0f, 0.5f,  false, omega::Display::percent },
    { "slideTime", "Slide Time",    0.0f, 1.0f, 0.35f, false, omega::Display::percent },
};

// VCO GROUP: which oscillators play the same sequence.
enum Group { separate, twoAndOne, together, numGroups };
constexpr int lineOf (int oscillator, int group) noexcept { return group == together || (group == twoAndOne && oscillator < 2) ? 0 : oscillator; }

// ---- What the knobs mean
constexpr int numOctaves = 6;
inline int octaveOf (float knob) noexcept { return std::clamp ((int) (knob * (float) numOctaves), 0, numOctaves - 1); } // 0 to 5, for the 1 to 6 on the display

// An octave either way in whole notes, and a semitone either way of the middle without a step, for detuning.
inline float semitonesOf (float knob) noexcept
{
    const float x = 2.0f * knob - 1.0f, far = std::fabs (x);
    constexpr float fine = 0.28f;
    const float s = far <= fine ? far / fine : 1.0f + std::round (11.0f * (far - fine) / (1.0f - fine));
    return x < 0.0f ? -s : s;
}
inline float knobOfSemitones (float s) noexcept
{
    const float far = std::fabs (s), x = far <= 1.0f ? 0.28f * far : 0.28f + 0.72f * (far - 1.0f) / 11.0f;
    return 0.5f + 0.5f * (s < 0.0f ? -x : x);
}
inline double attackSeconds (float knob) noexcept { return 0.0012 * std::pow (2500.0, (double) knob); }
inline double decaySeconds (float knob) noexcept { return 0.03 * std::pow (300.0, (double) knob); }
inline double lfoHertz (float knob) noexcept { return 0.08 * std::pow (500.0, (double) knob); }
inline double slideSeconds (float knob) noexcept { return 0.02 * std::pow (20.0, (double) knob); }
} // namespace omega::volcabass
