#pragma once

#include "Audio/MacroOscillator.h"

#include <Plugin/KnobSpec.h>

namespace omega::grind
{
// Every panel knob, in one table the engine and the host's parameter list are both built from.
enum Knob
{
    frequency, harmonics, timbre, morph, fmAmount, timbreAmount, morphAmount, gateColour, gateDecay,
    cutoff, resonance, filterMod, volume, attack, decay, sustain, oscMod, lfoRate, glide, vcMix, tempo, swing,
    numKnobs
};
using omega::Display;
inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    { "frequency",    "Frequency",        -1.0f, 1.0f, 0.0f,  false, Display::bipolarPercent },
    { "harmonics",    "Harmonics",         0.0f, 1.0f, 0.5f,  false, Display::percent },
    { "timbre",       "Timbre",            0.0f, 1.0f, 0.5f,  false, Display::percent },
    { "morph",        "Morph",             0.0f, 1.0f, 0.5f,  false, Display::percent },
    { "fmAmount",     "FM Amount",        -1.0f, 1.0f, 0.0f,  false, Display::bipolarPercent },
    { "timbreAmount", "Timbre Amount",    -1.0f, 1.0f, 0.0f,  false, Display::bipolarPercent },
    { "morphAmount",  "Morph Amount",     -1.0f, 1.0f, 0.0f,  false, Display::bipolarPercent },
    { "gateColour",   "Low-Pass Gate Colour", 0.0f, 1.0f, 0.5f, false, Display::percent },
    { "gateDecay",    "Low-Pass Gate Decay",  0.0f, 1.0f, 0.5f, false, Display::percent },
    { "cutoff",       "VCF Cutoff",       20.0f, 20000.0f, 8000.0f, true, Display::hertz },
    { "resonance",    "VCF Resonance",     0.0f, 1.0f, 0.1f,  false, Display::percent },
    { "filterMod",    "VCF Mod Amount",    0.0f, 1.0f, 0.0f,  false, Display::percent },
    { "volume",       "Volume",            0.0f, 1.0f, 0.4f,  false, Display::percent },
    { "attack",       "Attack",          0.002f, 3.0f, 0.002f, true, Display::seconds },
    { "decay",        "Decay",           0.002f, 5.0f, 0.4f,  true,  Display::seconds },
    { "sustain",      "Sustain",           0.0f, 1.0f, 0.5f,  false, Display::percent },
    { "oscMod",       "Osc Mod Amount",    0.0f, 1.0f, 0.0f,  false, Display::percent },
    { "lfoRate",      "LFO Rate",         0.01f, 350.0f, 4.0f, true, Display::hertz },
    { "glide",        "Glide",           0.002f, 3.0f, 0.06f, true,  Display::seconds },
    { "vcMix",        "VC Mix",            0.0f, 1.0f, 0.0f,  false, Display::percent },
    { "tempo",        "Tempo",            20.0f, 300.0f, 120.0f, true, Display::bpm },
    { "swing",        "Swing",            -1.0f, 1.0f, 0.0f,  false, Display::bipolarPercent },
};

// The oscillator's sounds as the host names them, in Model's order.
inline constexpr const char* modelNames[numModels] =
{
    "Analog", "Waveshaper", "Two-Operator FM", "Grains", "Additive", "Chords", "Speech", "Karplus String", "Super Saw", "Wavetable",
    "Rain", "Filtered Noise", "Dust", "Modal Strings", "FM Drum", "Bass Drum", "Snare Drum", "Hi-Hat", "Cowbell", "Toms",
    "Resonant Analog", "Phase Distortion", "Six-Operator FM 1", "Six-Operator FM 2", "Six-Operator FM 3", "Wave Terrain", "String Machine", "Chiptune"
};

// Everything with positions. The first position of a switch is the one on the left.
enum Choice
{
    model, range, filterMode, filterSource, filterPolarity, vcaMode, lfoShape, tempoInput, assign,
    arpMode, arpOrder, octave, stepMode, reverse, mute, hostSync, hostSteps,
    numChoices
};
struct ChoiceSpec { const char *id, *name; int initially, count; const char* labels[16]; };
inline constexpr ChoiceSpec choiceSpecs[numChoices] =
{
    { "model", "Model", 0, numModels, {} }, // modelNames
    { "range", "Frequency Range", 2, 9, { "C0", "C1", "C2", "C3", "C4", "C5", "C6", "C7", "All 8 Octaves" } },
    { "filterMode", "VCF Mode", 0, 2, { "Low Pass", "High Pass" } },
    { "filterSource", "VCF Mod Source", 0, 2, { "Envelope", "LFO" } },
    { "filterPolarity", "VCF Mod Polarity", 0, 2, { "Positive", "Negative" } },
    { "vcaMode", "VCA Mode", 0, 3, { "Envelope", "Low-Pass Gate", "On" } },
    { "lfoShape", "LFO Shape", 1, 2, { "Square", "Triangle" } },
    { "tempoInput", "Tempo Jack Takes", 0, 5, { "1 Pulse / Step", "2 Pulses / Beat", "24 Pulses / Beat", "48 Pulses / Beat", "CV" } },
    { "assign", "Assign Output", 0, 16, {} }, // omega::assignNames
    { "arpMode", "Arpeggiator", 0, 3, { "Off", "On", "Hold" } },
    { "arpOrder", "Arpeggio Order", 0, 8, { "Up", "Down", "Down & Up", "Random", "Up, +1 Octave", "Down, +1 Octave", "Up, -1 Octave", "Down, -1 Octave" } },
    { "octave", "Keyboard Octave", 3, 8, { "C0", "C1", "C2", "C3", "C4", "C5", "C6", "C7" } },
    { "stepMode", "Keys", 1, 2, { "Keyboard", "Steps" } },
    { "reverse", "Play Backwards", 0, 2, { "Off", "On" } },
    { "mute", "Mute Sequencer", 0, 2, { "Off", "On" } },
    { "hostSync", "Sync To Host", 1, 2, { "Off", "On" } },
    { "hostSteps", "Host Steps Per Quarter", 2, 4, { "1", "2", "4", "8" } },
};
enum VcaMode { vcaEnvelope, vcaGate, vcaOn };
enum TempoInput { tempoStep, tempo2, tempo24, tempo48, tempoCv };
enum ArpMode { arpOff, arpOn, arpHold };
inline constexpr int allOctaves = 8; // of range
} // namespace omega::grind
