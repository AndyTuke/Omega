#pragma once

#include <Plugin/KnobSpec.h>

namespace omega::pro1
{
// Every panel knob, in one table the engine and the host's parameter list are both built from.
enum Knob
{
    filEnvAmount, oscBAmount, lfoAmount,
    oscAFrequency, oscAWidth, oscBFrequency, oscBWidth, oscALevel, oscBLevel, noiseLevel, glide, lfoRate,
    cutoff, resonance, envAmount, keyboardAmount, filterAttack, filterDecay, filterSustain, filterRelease,
    ampAttack, ampDecay, ampSustain, ampRelease, masterTune, volume, modWheel,
    numKnobs
};

using omega::Display;
inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    { "filEnvAmount",   "Mod Filter Env Amount", 0.0f, 1.0f, 0.0f,  false, Display::percent },
    { "oscBAmount",     "Mod Osc B Amount",      0.0f, 1.0f, 0.0f,  false, Display::percent },
    { "lfoAmount",      "Mod LFO Amount",        0.0f, 1.0f, 0.15f, false, Display::percent },
    { "oscAFrequency",  "Osc A Frequency",      -7.0f, 7.0f, 0.0f,  false, Display::plain }, // semitones
    { "oscAWidth",      "Osc A Pulse Width",     0.0f, 1.0f, 0.5f,  false, Display::percent },
    { "oscBFrequency",  "Osc B Frequency",      -7.0f, 7.0f, 0.06f, false, Display::plain },
    { "oscBWidth",      "Osc B Pulse Width",     0.0f, 1.0f, 0.5f,  false, Display::percent },
    { "oscALevel",      "Osc A Level",           0.0f, 1.0f, 0.8f,  false, Display::percent },
    { "oscBLevel",      "Osc B Level",           0.0f, 1.0f, 0.0f,  false, Display::percent },
    { "noiseLevel",     "Noise / Ext Level",     0.0f, 1.0f, 0.0f,  false, Display::percent },
    { "glide",          "Glide Rate",            0.0f, 1.0f, 0.0f,  false, Display::percent },
    { "lfoRate",        "LFO / Clock Frequency", 0.1f, 30.0f, 6.0f, true,  Display::hertz },
    { "cutoff",         "Cutoff",                16.0f, 20000.0f, 900.0f, true, Display::hertz },
    { "resonance",      "Resonance",             0.0f, 1.0f, 0.2f,  false, Display::percent },
    { "envAmount",      "Filter Env Amount",     0.0f, 1.0f, 0.35f, false, Display::percent },
    { "keyboardAmount", "Filter Keyboard Amount",0.0f, 1.0f, 0.5f,  false, Display::percent },
    { "filterAttack",   "Filter Attack",         0.002f, 8.0f, 0.002f, true, Display::seconds },
    { "filterDecay",    "Filter Decay",          0.002f, 12.0f, 0.5f, true, Display::seconds },
    { "filterSustain",  "Filter Sustain",        0.0f, 1.0f, 0.3f,  false, Display::percent },
    { "filterRelease",  "Filter Release",        0.002f, 12.0f, 0.3f, true, Display::seconds },
    { "ampAttack",      "Amp Attack",            0.002f, 8.0f, 0.002f, true, Display::seconds },
    { "ampDecay",       "Amp Decay",             0.002f, 12.0f, 0.6f, true, Display::seconds },
    { "ampSustain",     "Amp Sustain",           0.0f, 1.0f, 0.8f,  false, Display::percent },
    { "ampRelease",     "Amp Release",           0.002f, 12.0f, 0.2f, true, Display::seconds },
    { "masterTune",     "Master Tune",          -2.0f, 2.0f, 0.0f,  false, Display::plain },
    { "volume",         "Volume",                0.0f, 1.0f, 0.7f,  false, Display::percent },
    { "modWheel",       "Mod Wheel",             0.0f, 1.0f, 0.0f,  false, Display::percent }, // not on the panel: MIDI's wheel adds to it
};

// The switches with two positions, in one table for the engine, the host and the panel.
enum Switch
{
    oscASaw, oscAPulse, oscSync, oscBSaw, oscBTriangle, oscBPulse, oscBLow, oscBKeyboard, glideAuto,
    lfoSaw, lfoTriangle, lfoPulse, record, poly, retrigger, repeatExternal, drone,
    envByWheel, oscBByWheel, lfoByWheel, // MODULATION's ROUTE: off is DIRECT
    numSwitches
};
struct SwitchSpec { const char *id, *name, *off, *on; bool initially; };
inline constexpr SwitchSpec switchSpecs[numSwitches] =
{
    { "oscASaw",      "Osc A Sawtooth",   "Off", "On", true },       { "oscAPulse",   "Osc A Pulse",     "Off", "On", false },
    { "oscSync",      "Osc A Sync",       "Off", "Sync", false },    { "oscBSaw",     "Osc B Sawtooth",  "Off", "On", true },
    { "oscBTriangle", "Osc B Triangle",   "Off", "On", false },      { "oscBPulse",   "Osc B Pulse",     "Off", "On", false },
    { "oscBLow",      "Osc B Range",      "Normal", "Lo Freq", false }, { "oscBKeyboard", "Osc B Keyboard", "Off", "Kybd", true },
    { "glideAuto",    "Glide Mode",       "Normal", "Auto", false }, { "lfoSaw",      "LFO Sawtooth",    "Off", "On", false },
    { "lfoTriangle",  "LFO Triangle",     "Off", "On", true },       { "lfoPulse",    "LFO Pulse",       "Off", "On", false },
    { "record",       "Sequencer Record", "Play", "Record", false }, { "poly",        "Keyboard Voices", "Mono", "Poly", false },
    { "retrigger",    "Trigger Mode",     "Normal", "Retrig", false }, { "repeat",    "Repeat / Ext",    "Normal", "Repeat/Ext", false },
    { "drone",        "Drone",            "Off", "Drone", false },
    { "envRoute",     "Mod Filter Env Route", "Direct", "Wheel", true }, { "oscBRoute", "Mod Osc B Route", "Direct", "Wheel", true },
    { "lfoRoute",     "Mod LFO Route",    "Direct", "Wheel", true },
};

// Where modulation goes; each takes the WHEEL's, none, or the DIRECT.
enum Destination { toOscAFrequency, toOscAWidth, toOscBFrequency, toOscBWidth, toFilter, numDestinations };
enum Bus { busDirect, busOff, busWheel }; // of every switch with three positions, the lowest first
struct DestinationSpec { const char *id, *name; int initially; };
inline constexpr DestinationSpec destinationSpecs[numDestinations] =
{
    { "oscAFrequencyMod", "Osc A Freq Mod", busWheel }, { "oscAWidthMod", "Osc A PW Mod", busOff }, { "oscBFrequencyMod", "Osc B Freq Mod", busWheel },
    { "oscBWidthMod", "Osc B PW Mod", busOff }, { "filterMod", "Filter Mod", busOff },
};

enum Bank { bank2, bankOff, bank1 };
enum Arpeggio { arpUpDown, arpOff, arpUp };
} // namespace omega::pro1
