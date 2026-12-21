#pragma once

#include <Plugin/KnobSpec.h>

namespace omega::mother32
{
// Every panel knob, in one table the engine and the host's parameter list are both built from.
enum Knob
{
    frequency, pulseWidth, mix, cutoff, resonance, volume,
    glide, vcoModAmount, vcfModAmount, lfoRate, attack, decay, vcMix, tempo, swing,
    numKnobs
};

using omega::Display;
inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    { "frequency",    "Frequency",         -1.0f,  1.0f,   0.0f,   false, Display::plain },
    { "pulseWidth",   "Pulse Width",        0.02f, 0.98f,  0.5f,   false, Display::percent },
    { "mix",          "Mix (VCO to Noise)", 0.0f,  1.0f,   0.0f,   false, Display::percent },
    { "cutoff",       "VCF Cutoff",         20.0f, 20000.0f, 1500.0f, true, Display::hertz },
    { "resonance",    "VCF Resonance",      0.0f,  1.0f,   0.3f,   false, Display::percent },
    { "volume",       "Volume",             0.0f,  1.0f,   0.7f,   false, Display::percent },
    { "glide",        "Glide",              0.002f, 3.0f,  0.08f,  true,  Display::seconds },
    { "vcoModAmount", "VCO Mod Amount",     0.0f,  1.0f,   0.0f,   false, Display::percent },
    { "vcfModAmount", "VCF Mod Amount",     0.0f,  1.0f,   0.35f,  false, Display::percent },
    { "lfoRate",      "LFO Rate",           0.1f,  350.0f, 5.0f,   true,  Display::hertz },
    { "attack",       "EG Attack",          0.001f, 5.0f,  0.003f, true,  Display::seconds },
    { "decay",        "EG Decay",           0.005f, 10.0f, 0.35f,  true,  Display::seconds },
    { "vcMix",        "VC Mix",             0.0f,  1.0f,   0.0f,   false, Display::percent },
    { "tempo",        "Tempo",              40.0f, 750.0f, 120.0f, true,  Display::bpm },
    { "swing",        "Swing",             -1.0f,  1.0f,   0.0f,   false, Display::bipolarPercent },
};

// What the ASSIGN jack carries (the original sets it from a MIDI program change).
inline constexpr const char* assignNames[16] =
{
    "Accent", "Clock", "Clock / 2", "Clock / 4", "Step Ramp", "Step Saw", "Step Triangle", "Step Random",
    "Step 1 Trigger", "MIDI Velocity", "MIDI Pressure", "MIDI Pitch Bend", "MIDI CC1", "MIDI CC2", "MIDI CC4", "MIDI CC7"
};

// Live MIDI values the ASSIGN jack can carry, 0 to 1 (pitch bend -1 to +1).
enum MidiValue { midiVelocity, midiPressure, midiBend, midiCc1, midiCc2, midiCc4, midiCc7, numMidiValues };
} // namespace omega::mother32
