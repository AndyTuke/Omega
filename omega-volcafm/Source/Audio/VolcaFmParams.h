#pragma once

#include <Plugin/KnobSpec.h>

#include <algorithm>
#include <cmath>

namespace omega::volcafm
{
inline constexpr int numVoices = 6, numSequences = 16, stepCount = 64;

// The knobs, the first eleven of them those the sequence remembers for each step: the two sliders and the clear knobs, but for
// TEMPO. Four move what the program has for all its modulators or all its carriers, and two its LFO.
enum Knob
{
    transpose, velocity, modAttack, modDecay, carAttack, carDecay, lfoRate, lfoDepth, algorithm, arpType, arpDiv, numMotionKnobs,
    chorusDepth = numMotionKnobs, reverbDepth, tempo, volume, numKnobs
};
inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    { "transpose",   "Transpose",        -36.0f, 36.0f, 0.0f, false, omega::Display::integer, 1.0f },
    { "velocity",    "Velocity",         -63.0f, 63.0f, 0.0f, false, omega::Display::integer, 1.0f },
    { "modAttack",   "Modulator Attack", -63.0f, 63.0f, 0.0f, false, omega::Display::integer, 1.0f },
    { "modDecay",    "Modulator Decay",  -63.0f, 63.0f, 0.0f, false, omega::Display::integer, 1.0f },
    { "carAttack",   "Carrier Attack",   -63.0f, 63.0f, 0.0f, false, omega::Display::integer, 1.0f },
    { "carDecay",    "Carrier Decay",    -63.0f, 63.0f, 0.0f, false, omega::Display::integer, 1.0f },
    { "lfoRate",     "LFO Rate",         -99.0f, 99.0f, 0.0f, false, omega::Display::integer, 1.0f },
    { "lfoDepth",    "LFO Pitch Depth",  -99.0f, 99.0f, 0.0f, false, omega::Display::integer, 1.0f },
    { "algorithm",   "Algorithm",          0.0f, 32.0f, 0.0f, false, omega::Display::integer, 1.0f }, // 0: the program's own
    { "arpType",     "Arp Type",           1.0f,  9.0f, 1.0f, false, omega::Display::integer, 1.0f },
    { "arpDiv",      "Arp Div",            1.0f, 11.0f, 3.0f, false, omega::Display::integer, 1.0f },
    { "chorusDepth", "Chorus Depth",       0.0f,  1.0f, 0.5f, false, omega::Display::percent },
    { "reverbDepth", "Reverb Depth",       0.0f,  1.0f, 0.4f, false, omega::Display::percent },
    { "tempo",       "Tempo",             10.0f, 600.0f, 120.0f, true, omega::Display::bpm },
    { "volume",      "Volume",             0.0f,  1.0f, 0.5f, false, omega::Display::percent },
};
// A recorded knob is a share of its travel.
constexpr float shareOf (int knob, float value) noexcept { return (value - knobSpecs[knob].min) / (knobSpecs[knob].max - knobSpecs[knob].min); }
inline int valueAt (int knob, float share) noexcept { return (int) std::lround (knobSpecs[knob].min + share * (knobSpecs[knob].max - knobSpecs[knob].min)); }

enum VoiceMode { poly, mono, unison, numVoiceModes };

// ---- The arpeggiator's two knobs
enum ArpOrder { rising, falling, anyOrder };
constexpr ArpOrder arpOrder (int type) noexcept { return (ArpOrder) ((type - 1) / 3); }
constexpr int arpOctaves (int type) noexcept { return 1 + (type - 1) % 3; }
inline constexpr const char* arpTypeNames[] = { "Rise 1", "Rise 2", "Rise 3", "Fall 1", "Fall 2", "Fall 3", "Rand 1", "Rand 2", "Rand 3" };
inline constexpr const char* arpDivNames[] = { "1/12", "1/8", "1/4", "1/3", "1/2", "2/3", "1/1", "3/2", "2/1", "3/1", "4/1" };
constexpr double arpBeats (int div) noexcept
{
    constexpr double beats[] = { 1.0 / 12.0, 1.0 / 8.0, 1.0 / 4.0, 1.0 / 3.0, 1.0 / 2.0, 2.0 / 3.0, 1.0, 1.5, 2.0, 3.0, 4.0 };
    return beats[std::clamp (div - 1, 0, 10)];
}
// The transpose slider moves by octaves unless its key says by notes: three each way.
inline int transposeBy (int slider, bool byNotes) noexcept { return byNotes ? slider : 12 * (int) std::lround ((double) slider / 12.0); }
} // namespace omega::volcafm
