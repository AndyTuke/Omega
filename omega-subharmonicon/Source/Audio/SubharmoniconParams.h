#pragma once

#include <Plugin/KnobSpec.h>

namespace omega::subharmonicon
{
// Every panel knob, in one table the engine and the host's parameter list are both built from.
enum Knob
{
    tempo, rhythm1, rhythm2, rhythm3, rhythm4,
    vco1Freq, vco2Freq, vco1Sub1, vco1Sub2, vco2Sub1, vco2Sub2,
    vco1Level, vco1Sub1Level, vco1Sub2Level, vco2Level, vco2Sub1Level, vco2Sub2Level,
    cutoff, resonance, vcfEgAmt, volume,
    vcfAttack, vcfDecay, vcaAttack, vcaDecay,
    seq1Step1, seq1Step2, seq1Step3, seq1Step4, seq2Step1, seq2Step2, seq2Step3, seq2Step4,
    numKnobs
};

inline constexpr int numRhythms = 4, numSequencers = 2, stepsPerSequencer = 4;

using omega::Display;
inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    { "tempo",   "Tempo",    0.333f, 50.0f, 4.0f, true, Display::perSecond },
    { "rhythm1", "Rhythm 1", 1.0f, 16.0f, 15.0f, false, Display::divisionReversed, 1.0f },
    { "rhythm2", "Rhythm 2", 1.0f, 16.0f, 14.0f, false, Display::divisionReversed, 1.0f },
    { "rhythm3", "Rhythm 3", 1.0f, 16.0f, 13.0f, false, Display::divisionReversed, 1.0f },
    { "rhythm4", "Rhythm 4", 1.0f, 16.0f, 12.0f, false, Display::divisionReversed, 1.0f },
    { "vco1Freq", "VCO 1 Frequency", 261.63f, 4186.0f, 261.63f, true, Display::hertz },
    { "vco2Freq", "VCO 2 Frequency", 261.63f, 4186.0f, 392.0f, true, Display::hertz },
    { "vco1Sub1", "VCO 1 Sub 1 Division", 1.0f, 16.0f, 2.0f, false, Display::integer, 1.0f },
    { "vco1Sub2", "VCO 1 Sub 2 Division", 1.0f, 16.0f, 3.0f, false, Display::integer, 1.0f },
    { "vco2Sub1", "VCO 2 Sub 1 Division", 1.0f, 16.0f, 2.0f, false, Display::integer, 1.0f },
    { "vco2Sub2", "VCO 2 Sub 2 Division", 1.0f, 16.0f, 5.0f, false, Display::integer, 1.0f },
    { "vco1Level",     "VCO 1 Level",       0.0f, 1.0f, 0.6f, false, Display::percent },
    { "vco1Sub1Level", "VCO 1 Sub 1 Level", 0.0f, 1.0f, 0.5f, false, Display::percent },
    { "vco1Sub2Level", "VCO 1 Sub 2 Level", 0.0f, 1.0f, 0.4f, false, Display::percent },
    { "vco2Level",     "VCO 2 Level",       0.0f, 1.0f, 0.4f, false, Display::percent },
    { "vco2Sub1Level", "VCO 2 Sub 1 Level", 0.0f, 1.0f, 0.4f, false, Display::percent },
    { "vco2Sub2Level", "VCO 2 Sub 2 Level", 0.0f, 1.0f, 0.3f, false, Display::percent },
    { "cutoff",    "VCF Cutoff",    20.0f, 20000.0f, 3000.0f, true, Display::hertz },
    { "resonance", "VCF Resonance", 0.0f, 1.0f, 0.25f, false, Display::percent },
    { "vcfEgAmt",  "VCF EG Amount", -1.0f, 1.0f, 0.4f, false, Display::bipolarPercent },
    { "volume",    "Volume",        0.0f, 1.0f, 0.7f, false, Display::percent },
    { "vcfAttack", "VCF Attack", 0.001f, 10.0f, 0.005f, true, Display::seconds },
    { "vcfDecay",  "VCF Decay",  0.005f, 10.0f, 0.4f,   true, Display::seconds },
    { "vcaAttack", "VCA Attack", 0.001f, 10.0f, 0.003f, true, Display::seconds },
    { "vcaDecay",  "VCA Decay",  0.005f, 10.0f, 0.6f,   true, Display::seconds },
    { "seq1Step1", "Seq 1 Step 1", -1.0f, 1.0f, 0.0f,      false, Display::bipolarPercent },
    { "seq1Step2", "Seq 1 Step 2", -1.0f, 1.0f, 0.1667f,   false, Display::bipolarPercent },
    { "seq1Step3", "Seq 1 Step 3", -1.0f, 1.0f, 0.2917f,   false, Display::bipolarPercent },
    { "seq1Step4", "Seq 1 Step 4", -1.0f, 1.0f, 0.0833f,   false, Display::bipolarPercent },
    { "seq2Step1", "Seq 2 Step 1", -1.0f, 1.0f, 0.0f,      false, Display::bipolarPercent },
    { "seq2Step2", "Seq 2 Step 2", -1.0f, 1.0f, -0.5f,     false, Display::bipolarPercent },
    { "seq2Step3", "Seq 2 Step 3", -1.0f, 1.0f, 0.2917f,   false, Display::bipolarPercent },
    { "seq2Step4", "Seq 2 Step 4", -1.0f, 1.0f, 0.125f,    false, Display::bipolarPercent },
};

// What each sequencer's steps modify: the oscillator's pitch, and the two subharmonic divisions.
enum Assign { assignOsc, assignSub1, assignSub2, numAssigns };

// How much a step knob's full travel moves a pitch, in octaves each way (SEQ OCT).
inline constexpr float seqOctaves[3] = { 5.0f, 2.0f, 1.0f };
} // namespace omega::subharmonicon
