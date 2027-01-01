#pragma once

#include <Plugin/KnobSpec.h>

namespace omega::mc202
{
// Every slider and knob, in one table the engine and the host's parameter list are both built from. A slider is where it
// stands, 0 to 1: what that comes to is worked out from the circuit (Mc202Voice).
enum Knob
{
    lfoRate, lfoDelay, vcoMod, pulseWidth, pulseLevel, sawLevel, subLevel,
    cutoff, resonance, envDepth, modDepth, keyFollow, attack, decay, sustain, release,
    tune, portamento, tempo, accent, volume,
    numKnobs
};

using omega::Display;
inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    { "lfoRate",    "LFO Rate",          0.0f, 1.0f, 0.6f,   false, Display::percent },
    { "lfoDelay",   "LFO Delay",         0.0f, 1.0f, 0.0f,   false, Display::percent },
    { "vcoMod",     "VCO Mod",           0.0f, 1.0f, 0.0f,   false, Display::percent },
    { "pulseWidth", "VCO Pulse Width",   0.0f, 1.0f, 0.0f,   false, Display::percent },
    { "pulse",      "Mixer Pulse",       0.0f, 1.0f, 0.0f,   false, Display::percent },
    { "saw",        "Mixer Sawtooth",    0.0f, 1.0f, 1.0f,   false, Display::percent },
    { "sub",        "Mixer Sub Osc",     0.0f, 1.0f, 0.5f,   false, Display::percent },
    { "cutoff",     "VCF Frequency",     10.0f, 20000.0f, 300.0f, true, Display::hertz },
    { "resonance",  "VCF Resonance",     0.0f, 1.0f, 0.35f,  false, Display::percent },
    { "envDepth",   "VCF Env",           0.0f, 1.0f, 0.4f,   false, Display::percent },
    { "modDepth",   "VCF Mod",           0.0f, 1.0f, 0.0f,   false, Display::percent },
    { "keyFollow",  "VCF Kybd",          0.0f, 1.0f, 0.3f,   false, Display::percent },
    { "attack",     "Env Attack",        0.0f, 1.0f, 0.0f,   false, Display::percent },
    { "decay",      "Env Decay",         0.0f, 1.0f, 0.5f,   false, Display::percent },
    { "sustain",    "Env Sustain",       0.0f, 1.0f, 0.6f,   false, Display::percent },
    { "release",    "Env Release",       0.0f, 1.0f, 0.25f,  false, Display::percent },
    { "tune",       "Tune",             -100.0f, 100.0f, 0.0f, false, Display::cents },
    { "portamento", "Portamento",        0.0f, 1.0f, 0.35f,  false, Display::percent },
    { "tempo",      "Tempo",             40.0f, 300.0f, 120.0f, true, Display::bpm },
    { "accent",     "Accent",            0.0f, 1.0f, 0.3f,   false, Display::percent },
    { "volume",     "Volume",            0.0f, 1.0f, 0.78f,   false, Display::percent },
};

// The switches. The first position is the lowest on the panel.
enum Choice { range, widthSource, subWave, ampSource, numChoices };
struct ChoiceSpec { const char *id, *name; const char* labels[4]; int count, initially; };
inline constexpr ChoiceSpec choiceSpecs[numChoices] =
{
    { "range",       "VCO Range",         { "16'", "8'", "4'", "2'" }, 4, 1 },
    { "widthSource", "Pulse Width Source", { "Env", "Manual", "LFO", "" }, 3, 1 },
    { "subWave",     "Sub Osc Wave",      { "2 Oct Down Pulse", "2 Oct Down Square", "1 Oct Down Square", "" }, 3, 2 },
    { "ampSource",   "VCA Control",       { "Gate", "Env", "", "" }, 2, 1 },
};
enum WidthSource { widthByEnv, widthByHand, widthByLfo };
enum SubWave { subTwoPulse, subTwoSquare, subOneSquare };
enum AmpSource { ampByGate, ampByEnv };
} // namespace omega::mc202
