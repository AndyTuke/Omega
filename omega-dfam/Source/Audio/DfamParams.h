#pragma once

#include <Plugin/KnobSpec.h>

namespace omega::dfam
{
// Every panel knob, in one table the engine and the host's parameter list are both built from.
// The eight sequencer steps are consecutive, so a step's knobs are found by adding the step number.
enum Knob
{
    tempo, vco1Freq, vco2Freq, vco1EgAmt, vco2EgAmt, vcoDecay, fmAmt,
    vco1Level, noiseLevel, vco2Level,
    cutoff, resonance, vcfDecay, vcfEgAmt, noiseVcfMod,
    vcaDecay, volume,
    pitch1, pitch2, pitch3, pitch4, pitch5, pitch6, pitch7, pitch8,
    velocity1, velocity2, velocity3, velocity4, velocity5, velocity6, velocity7, velocity8,
    numKnobs
};

inline constexpr int numSteps = 8;

using omega::Display;
inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    { "tempo",       "Tempo",                0.7f,   700.0f, 4.0f,    true,  Display::perSecond },
    { "vco1Freq",    "VCO 1 Frequency",      8.0f,   8192.0f, 65.0f,  true,  Display::hertz },
    { "vco2Freq",    "VCO 2 Frequency",      8.0f,   8192.0f, 97.0f,  true,  Display::hertz },
    { "vco1EgAmt",   "VCO 1 EG Amount",     -1.0f,   1.0f,  0.0f,    false, Display::bipolarPercent },
    { "vco2EgAmt",   "VCO 2 EG Amount",     -1.0f,   1.0f,  0.0f,    false, Display::bipolarPercent },
    { "vcoDecay",    "VCO Decay",            0.002f, 5.0f,   0.08f,   true,  Display::seconds },
    { "fmAmt",       "1 to 2 FM Amount",     0.0f,   1.0f,   0.0f,    false, Display::percent },
    { "vco1Level",   "VCO 1 Level",          0.0f,   1.0f,   0.8f,    false, Display::percent },
    { "noiseLevel",  "Noise / Ext Level",    0.0f,   1.0f,   0.0f,    false, Display::percent },
    { "vco2Level",   "VCO 2 Level",          0.0f,   1.0f,   0.5f,    false, Display::percent },
    { "cutoff",      "VCF Cutoff",           20.0f,  20000.0f, 2500.0f, true, Display::hertz },
    { "resonance",   "VCF Resonance",        0.0f,   1.0f,   0.25f,   false, Display::percent },
    { "vcfDecay",    "VCF Decay",            0.01f,  10.0f,  0.25f,   true,  Display::seconds },
    { "vcfEgAmt",    "VCF EG Amount",       -1.0f,   1.0f,   0.35f,   false, Display::bipolarPercent },
    { "noiseVcfMod", "Noise / VCF Mod",      0.0f,   1.0f,   0.0f,    false, Display::percent },
    { "vcaDecay",    "VCA Decay",            0.005f, 10.0f,  0.3f,    true,  Display::seconds },
    { "volume",      "Volume",               0.0f,   1.0f,   0.7f,    false, Display::percent },
    { "pitch1", "Step 1 Pitch", -5.0f, 5.0f, 0.0f, false, Display::plain },
    { "pitch2", "Step 2 Pitch", -5.0f, 5.0f, 0.0f, false, Display::plain },
    { "pitch3", "Step 3 Pitch", -5.0f, 5.0f, 0.0f, false, Display::plain },
    { "pitch4", "Step 4 Pitch", -5.0f, 5.0f, 0.0f, false, Display::plain },
    { "pitch5", "Step 5 Pitch", -5.0f, 5.0f, 0.0f, false, Display::plain },
    { "pitch6", "Step 6 Pitch", -5.0f, 5.0f, 0.0f, false, Display::plain },
    { "pitch7", "Step 7 Pitch", -5.0f, 5.0f, 0.0f, false, Display::plain },
    { "pitch8", "Step 8 Pitch", -5.0f, 5.0f, 0.0f, false, Display::plain },
    { "velocity1", "Step 1 Velocity", 0.0f, 5.0f, 4.0f, false, Display::plain },
    { "velocity2", "Step 2 Velocity", 0.0f, 5.0f, 4.0f, false, Display::plain },
    { "velocity3", "Step 3 Velocity", 0.0f, 5.0f, 4.0f, false, Display::plain },
    { "velocity4", "Step 4 Velocity", 0.0f, 5.0f, 4.0f, false, Display::plain },
    { "velocity5", "Step 5 Velocity", 0.0f, 5.0f, 4.0f, false, Display::plain },
    { "velocity6", "Step 6 Velocity", 0.0f, 5.0f, 4.0f, false, Display::plain },
    { "velocity7", "Step 7 Velocity", 0.0f, 5.0f, 4.0f, false, Display::plain },
    { "velocity8", "Step 8 Velocity", 0.0f, 5.0f, 4.0f, false, Display::plain },
};

// What the SEQ PITCH MOD switch sends the sequencer's pitch to.
enum class SeqPitchMod { both, off, vco2 };
} // namespace omega::dfam
