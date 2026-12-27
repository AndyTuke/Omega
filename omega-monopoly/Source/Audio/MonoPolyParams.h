#pragma once

#include <Plugin/KnobSpec.h>

namespace omega::monopoly
{
inline constexpr int numVcos = 4;

// Every panel knob that turns freely, in one table the engine and the host's parameter list are both built from.
enum Knob
{
    volume, mg1Rate, mg2Rate, pwmAmount, pulseWidth, detune, portamento, masterTune,
    tune2, tune3, tune4, level1, level2, level3, level4, noiseLevel,
    cutoff, resonance, envAmount, keyTrack,
    filterAttack, filterDecay, filterSustain, filterRelease, ampAttack, ampDecay, ampSustain, ampRelease,
    bendAmount, mg1Amount, crossMod, freqMod, modWheel,
    numKnobs
};

using omega::Display;
inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    { "volume",        "Volume",             0.0f, 1.0f, 0.7f,   false, Display::percent },
    { "mg1Rate",       "MG1 Frequency",      0.05f, 25.0f, 5.5f, true,  Display::hertz },
    { "mg2Rate",       "MG2 Frequency",      0.05f, 25.0f, 5.0f, true,  Display::hertz },
    { "pwmAmount",     "PWM Intensity",      0.0f, 1.0f, 0.5f,   false, Display::percent },
    { "pulseWidth",    "Pulse Width",        0.0f, 1.0f, 0.0f,   false, Display::percent },
    { "detune",        "Detune",             0.0f, 1.0f, 0.1f,   false, Display::percent },
    { "portamento",    "Portamento Time",    0.0f, 1.0f, 0.0f,   false, Display::percent },
    { "masterTune",    "Master Tune",       -2.0f, 2.0f, 0.0f,   false, Display::plain }, // semitones
    { "tune2",         "VCO 2 Tune",       -12.0f, 12.0f, 0.0f,  false, Display::plain },
    { "tune3",         "VCO 3 Tune",       -12.0f, 12.0f, 0.0f,  false, Display::plain },
    { "tune4",         "VCO 4 Tune",       -12.0f, 12.0f, 0.0f,  false, Display::plain },
    { "level1",        "VCO 1 Level",        0.0f, 1.0f, 0.8f,   false, Display::percent },
    { "level2",        "VCO 2 Level",        0.0f, 1.0f, 0.8f,   false, Display::percent },
    { "level3",        "VCO 3 Level",        0.0f, 1.0f, 0.8f,   false, Display::percent },
    { "level4",        "VCO 4 Level",        0.0f, 1.0f, 0.8f,   false, Display::percent },
    { "noiseLevel",    "Noise Level",        0.0f, 1.0f, 0.0f,   false, Display::percent },
    { "cutoff",        "Cutoff",             16.0f, 20000.0f, 1200.0f, true, Display::hertz },
    { "resonance",     "Resonance",          0.0f, 1.0f, 0.15f,  false, Display::percent },
    { "envAmount",     "VCF EG Intensity",  -1.0f, 1.0f, 0.3f,   false, Display::percent },
    { "keyTrack",      "VCF Keyboard Track", 0.0f, 1.0f, 0.5f,   false, Display::percent },
    { "filterAttack",  "VCF Attack",         0.002f, 10.0f, 0.002f, true, Display::seconds },
    { "filterDecay",   "VCF Decay",          0.002f, 15.0f, 0.6f, true, Display::seconds },
    { "filterSustain", "VCF Sustain",        0.0f, 1.0f, 0.4f,   false, Display::percent },
    { "filterRelease", "VCF Release",        0.002f, 15.0f, 0.3f, true, Display::seconds },
    { "ampAttack",     "VCA Attack",         0.002f, 10.0f, 0.002f, true, Display::seconds },
    { "ampDecay",      "VCA Decay",          0.002f, 15.0f, 0.8f, true, Display::seconds },
    { "ampSustain",    "VCA Sustain",        0.0f, 1.0f, 0.8f,   false, Display::percent },
    { "ampRelease",    "VCA Release",        0.002f, 15.0f, 0.25f, true, Display::seconds },
    { "bendAmount",    "Bend Intensity",     0.0f, 1.0f, 0.1667f, false, Display::percent }, // full is an octave: this is two semitones
    { "mg1Amount",     "MG1 Wheel Intensity",0.0f, 1.0f, 0.3f,   false, Display::percent },
    { "crossMod",      "X-Mod",              0.0f, 1.0f, 0.3f,   false, Display::percent },
    { "freqMod",       "Freq Mod",           0.0f, 1.0f, 0.4f,   false, Display::percent },
    { "modWheel",      "MG1 Wheel",          0.0f, 1.0f, 0.0f,   false, Display::percent }, // not on the panel: MIDI's wheel adds to it
};

// Everything with positions, in one table for the engine, the host and the panel. The first position of a slide switch is
// the lowest on the panel, of a turning switch the furthest left.
enum Choice
{
    wave1, wave2, wave3, wave4, octave1, octave2, octave3, octave4, mg1Wave, outputRange, pwmSource,
    freqModSource, modMode, modPairs, transpose, bendTo, mg1To, arpRange, arpOrder, arpMode, keyAssign,
    effects, hold, trigger, autoDamp,
    numChoices
};
struct ChoiceSpec { const char *id, *name; int initially, count; const char* labels[4]; };
inline constexpr ChoiceSpec choiceSpecs[numChoices] =
{
    { "wave1", "VCO 1 Waveform", 1, 4, { "Triangle", "Saw", "PWM", "PW" } },
    { "wave2", "VCO 2 Waveform", 1, 4, { "Triangle", "Saw", "PWM", "PW" } },
    { "wave3", "VCO 3 Waveform", 1, 4, { "Triangle", "Saw", "PWM", "PW" } },
    { "wave4", "VCO 4 Waveform", 1, 4, { "Triangle", "Saw", "PWM", "PW" } },
    { "octave1", "VCO 1 Octave", 1, 4, { "16'", "8'", "4'", "2'" } },
    { "octave2", "VCO 2 Octave", 1, 4, { "16'", "8'", "4'", "2'" } },
    { "octave3", "VCO 3 Octave", 1, 4, { "16'", "8'", "4'", "2'" } },
    { "octave4", "VCO 4 Octave", 1, 4, { "16'", "8'", "4'", "2'" } },
    { "mg1Wave", "MG1 Waveform", 0, 4, { "Triangle", "Falling Saw", "Rising Saw", "Square" } },
    { "outputRange", "Output Range", 2, 3, { "Off", "Low", "High" } },
    { "pwmSource", "PWM Source", 0, 3, { "MG2", "MG1", "VCF EG" } },
    { "freqModSource", "Freq Mod Source", 1, 2, { "MG1", "VCF EG" } },
    { "modMode", "Effects Mode", 2, 3, { "X-Mod", "S & X", "Sync" } },
    { "modPairs", "Effects Pairs", 1, 2, { "Double", "Single" } },
    { "transpose", "Transpose", 1, 3, { "Down", "Normal", "Up" } },
    { "bendTo", "Bend To", 1, 3, { "VCF", "Pitch", "VCO 1 / Slaves" } },
    { "mg1To", "MG1 Wheel To", 1, 3, { "VCF", "Pitch", "VCO 1 / Slaves" } },
    { "arpRange", "Arpeggio Range", 0, 3, { "1 Octave", "2 Octaves", "Full" } },
    { "arpOrder", "Arpeggio Order", 2, 3, { "Up/Down", "Down", "Up" } },
    { "arpMode", "Arpeggiator", 0, 3, { "Off", "On", "Latch" } },
    { "keyAssign", "Key Assign Mode", 1, 4, { "Chord Memory", "Unison", "Unison/Share", "Poly" } },
    { "effects", "Effects", 0, 2, { "Off", "On" } },
    { "hold", "Hold", 0, 2, { "Off", "On" } },
    { "trigger", "Trigger", 1, 2, { "Multiple", "Single" } },
    { "autoDamp", "Auto Damp", 1, 2, { "Off", "On" } },
};

enum Wave { waveTriangle, waveSaw, wavePwm, wavePw };
enum MgWave { mgTriangle, mgFalling, mgRising, mgSquare };
enum PwmSource { pwmMg2, pwmMg1, pwmEnv };
enum ModMode { modeXMod, modeBoth, modeSync };
enum WheelTo { toFilter, toPitch, toVco, numWheelPlaces };
enum ArpOrder { orderUpDown, orderDown, orderUp };
enum ArpMode { arpOff, arpOn, arpLatch };
enum KeyAssign { assignChord, assignUnison, assignShare, assignPoly };
} // namespace omega::monopoly
