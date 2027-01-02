#pragma once

#include <Plugin/DrumMachineInfo.h>
#include <Plugin/KnobSpec.h>

namespace omega::rd8
{
// The strips of the panel from left to right. ACCENT is a row of the pattern like the others, but makes no sound.
enum Voice
{
    accent, bassDrum, snare, lowTom, midTom, hiTom, rimShot, handClap, cowbell, cymbal, openHat, closedHat,
    numVoices
};

// The five strips with a switch, each an instrument of its own the other way.
enum Switch { lowConga, midConga, hiConga, claves, maracas, numSwitches };
inline constexpr Voice switchedVoice[numSwitches] = { lowTom, midTom, hiTom, rimShot, handClap };

// Every strip's LEVEL first, so that firstLevel + voice is it.
inline constexpr int firstLevel = 0;
enum Knob
{
    bassTuning = numVoices, bassTone, bassDecay, snareTone, snareSnappy, lowTuning, midTuning, hiTuning, clapOffset,
    cymbalTone, cymbalDecay, openTone, openDecay, closedTone,
    volume, tempo, swing, chance, flam, attack, sustain, cutoff, resonance,
    numKnobs
};

using omega::Display;

inline constexpr float asTheOriginal = 0.31f, middleDot = 0.55f; // where the orange dots are printed by the knobs the original has not got

inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    { "accentLevel",    "Accent Level",       0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "bassLevel",      "Bass Drum Level",    0.0f,   1.0f,    0.75f, false, Display::percent },
    { "snareLevel",     "Snare Drum Level",   0.0f,   1.0f,    0.75f, false, Display::percent },
    { "lowTomLevel",    "Low Tom Level",      0.0f,   1.0f,    0.75f, false, Display::percent },
    { "midTomLevel",    "Mid Tom Level",      0.0f,   1.0f,    0.75f, false, Display::percent },
    { "hiTomLevel",     "Hi Tom Level",       0.0f,   1.0f,    0.75f, false, Display::percent },
    { "rimShotLevel",   "Rim Shot Level",     0.0f,   1.0f,    0.75f, false, Display::percent },
    { "handClapLevel",  "Hand Clap Level",    0.0f,   1.0f,    0.75f, false, Display::percent },
    { "cowbellLevel",   "Cowbell Level",      0.0f,   1.0f,    0.75f, false, Display::percent },
    { "cymbalLevel",    "Cymbal Level",       0.0f,   1.0f,    0.75f, false, Display::percent },
    { "openHatLevel",   "Open Hat Level",     0.0f,   1.0f,    0.75f, false, Display::percent },
    { "closedHatLevel", "Closed Hat Level",   0.0f,   1.0f,    0.75f, false, Display::percent },
    { "bassTuning",     "Bass Drum Tuning",   0.0f,   1.0f,    asTheOriginal, false, Display::percent },
    { "bassTone",       "Bass Drum Tone",     0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "bassDecay",      "Bass Drum Decay",    0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "snareTone",      "Snare Drum Tone",    0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "snareSnappy",    "Snare Drum Snappy",  0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "lowTuning",      "Low Tom Tuning",     0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "midTuning",      "Mid Tom Tuning",     0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "hiTuning",       "Hi Tom Tuning",      0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "clapOffset",     "Hand Clap Offset",   0.0f,   1.0f,    middleDot, false, Display::percent },
    { "cymbalTone",     "Cymbal Tone",        0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "cymbalDecay",    "Cymbal Decay",       0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "openTone",       "Open Hat Tone",      0.0f,   1.0f,    middleDot, false, Display::percent },
    { "openDecay",      "Open Hat Decay",     0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "closedTone",     "Closed Hat Tone",    0.0f,   1.0f,    middleDot, false, Display::percent },
    { "volume",         "Volume",             0.0f,   1.0f,    0.7f,  false, Display::percent },
    { "tempo",          "Tempo",             20.0f, 240.0f,  120.0f,  false, Display::bpm },
    { "swing",          "Swing",              0.5f,   0.75f,   0.5f,  false, Display::percent }, // where the second of each pair of steps falls
    { "chance",         "Probability",        0.0f,   1.0f,    0.5f,  false, Display::percent }, // of the steps marked with PROB
    { "flam",           "Flam",               0.0f,  24.0f,   10.0f,  false, Display::integer, 1.0f },
    { "waveAttack",     "Wave Attack",       -1.0f,   1.0f,    0.0f,  false, Display::bipolarPercent },
    { "waveSustain",    "Wave Sustain",      -1.0f,   1.0f,    0.0f,  false, Display::bipolarPercent },
    { "cutoff",         "Filter Cutoff",     30.0f, 18000.0f, 18000.0f, true, Display::hertz },
    { "resonance",      "Filter Resonance",   0.0f,   1.0f,    0.0f,  false, Display::percent },
};

inline constexpr omega::DrumChannel strips[numVoices] = {
    { "accent", "Accent" }, { "bass", "Bass Drum" }, { "snare", "Snare Drum" }, { "lowTom", "Low Tom" }, { "midTom", "Mid Tom" }, { "hiTom", "Hi Tom" },
    { "rimShot", "Rim Shot" }, { "handClap", "Hand Clap" }, { "cowbell", "Cowbell" }, { "cymbal", "Cymbal" }, { "openHat", "Open Hat" }, { "closedHat", "Closed Hat" } };
inline constexpr const char* voiceNames[numVoices] = {
    "Accent", "Bass Drum", "Snare Drum", "Low Tom", "Mid Tom", "Hi Tom", "Rim Shot", "Hand Clap", "Cowbell", "Cymbal", "Open Hat", "Closed Hat" };
inline constexpr struct { const char *id, *name, *off, *on; } switchSpecs[numSwitches] = {
    { "lowConga", "Low Tom / Conga", "Low Tom", "Low Conga" }, { "midConga", "Mid Tom / Conga", "Mid Tom", "Mid Conga" }, { "hiConga", "Hi Tom / Conga", "Hi Tom", "Hi Conga" },
    { "claves", "Rim Shot / Claves", "Rim Shot", "Claves" }, { "maracas", "Hand Clap / Maracas", "Hand Clap", "Maracas" } };
inline constexpr omega::DrumMachineInfo machineInfo { .voiceNames = voiceNames, .numVoices = numVoices, .channels = strips, .numChannels = numVoices,
                                                      .firstVoice = bassDrum, .playsPads = false, .accentFirst = true };
} // namespace omega::rd8
