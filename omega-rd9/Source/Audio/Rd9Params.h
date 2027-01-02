#pragma once

#include <Plugin/DrumMachineInfo.h>
#include <Plugin/KnobSpec.h>

namespace omega::rd9
{
// In the order of the panel's keys. ACCENT is a row of the pattern like the others, but makes no sound.
enum Voice
{
    accent, bassDrum, snare, lowTom, midTom, hiTom, rimShot, handClap, closedHat, openHat, crash, ride,
    numVoices
};

enum Knob
{
    accentLevel,
    bassTune, bassLevel, bassAttack, bassDecay, bassDepth, bassPitch,
    snareTune, snareLevel, snareTone, snareSnappy,
    lowTune, lowLevel, lowDecay, midTune, midLevel, midDecay, hiTune, hiLevel, hiDecay,
    rimLevel, clapLevel,
    hatTune, hatLevel, closedDecay, openDecay, // one LEVEL for both hats
    crashLevel, rideLevel, crashTune, rideTune,
    volume, tempo, swing, chance, flam, attack, sustain, cutoff, resonance,
    numKnobs
};

using omega::Display;

inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    { "accentLevel",  "Accent Level",         0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "bassTune",     "Bass Drum Tune",       0.0f,   1.0f,    0.5f,  false, Display::percent }, // how long the note takes to fall
    { "bassLevel",    "Bass Drum Level",      0.0f,   1.0f,    0.75f, false, Display::percent },
    { "bassAttack",   "Bass Drum Attack",     0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "bassDecay",    "Bass Drum Decay",      0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "bassDepth",    "Bass Drum Pitch Depth", 0.0f,  1.0f,    0.5f,  false, Display::percent },
    { "bassPitch",    "Bass Drum Pitch",      0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "snareTune",    "Snare Drum Tune",      0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "snareLevel",   "Snare Drum Level",     0.0f,   1.0f,    0.75f, false, Display::percent },
    { "snareTone",    "Snare Drum Tone",      0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "snareSnappy",  "Snare Drum Snappy",    0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "lowTune",      "Low Tom Tune",         0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "lowLevel",     "Low Tom Level",        0.0f,   1.0f,    0.75f, false, Display::percent },
    { "lowDecay",     "Low Tom Decay",        0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "midTune",      "Mid Tom Tune",         0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "midLevel",     "Mid Tom Level",        0.0f,   1.0f,    0.75f, false, Display::percent },
    { "midDecay",     "Mid Tom Decay",        0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "hiTune",       "Hi Tom Tune",          0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "hiLevel",      "Hi Tom Level",         0.0f,   1.0f,    0.75f, false, Display::percent },
    { "hiDecay",      "Hi Tom Decay",         0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "rimLevel",     "Rim Shot Level",       0.0f,   1.0f,    0.75f, false, Display::percent },
    { "clapLevel",    "Hand Clap Level",      0.0f,   1.0f,    0.75f, false, Display::percent },
    { "hatTune",      "Hi Hat Tune",          0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "hatLevel",     "Hi Hat Level",         0.0f,   1.0f,    0.75f, false, Display::percent },
    { "closedDecay",  "Closed Hat Decay",     0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "openDecay",    "Open Hat Decay",       0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "crashLevel",   "Crash Level",          0.0f,   1.0f,    0.75f, false, Display::percent },
    { "rideLevel",    "Ride Level",           0.0f,   1.0f,    0.75f, false, Display::percent },
    { "crashTune",    "Crash Tune",           0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "rideTune",     "Ride Tune",            0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "volume",       "Volume",               0.0f,   1.0f,    0.5f,  false, Display::percent },
    { "tempo",        "Tempo",               20.0f, 240.0f,  120.0f,  false, Display::bpm },
    { "swing",        "Swing",                0.25f,  0.75f,   0.5f,  false, Display::percent }, // where the second of each pair of steps falls: 50 % is straight, less is early
    { "chance",       "Probability",          0.0f,   1.0f,    0.5f,  false, Display::percent }, // of the steps marked with PROB
    { "flam",         "Flam",                 0.0f,  24.0f,   10.0f,  false, Display::integer, 1.0f },
    { "waveAttack",   "Wave Attack",         -1.0f,   1.0f,    0.0f,  false, Display::bipolarPercent },
    { "waveSustain",  "Wave Sustain",        -1.0f,   1.0f,    0.0f,  false, Display::bipolarPercent },
    { "cutoff",       "Filter Cutoff",       30.0f, 18000.0f, 18000.0f, true, Display::hertz },
    { "resonance",    "Filter Resonance",     0.0f,   1.0f,    0.0f,  false, Display::percent },
};

inline constexpr omega::DrumChannel strips[numVoices] = {
    { "accent", "Accent" }, { "bass", "Bass Drum" }, { "snare", "Snare Drum" }, { "lowTom", "Low Tom" }, { "midTom", "Mid Tom" }, { "hiTom", "Hi Tom" },
    { "rimShot", "Rim Shot" }, { "handClap", "Hand Clap" }, { "closedHat", "Closed Hat" }, { "openHat", "Open Hat" }, { "crash", "Crash" }, { "ride", "Ride" } };
inline constexpr const char* voiceNames[numVoices] = {
    "Accent", "Bass Drum", "Snare Drum", "Low Tom", "Mid Tom", "Hi Tom", "Rim Shot", "Hand Clap", "Closed Hat", "Open Hat", "Crash", "Ride" };
inline constexpr omega::DrumMachineInfo machineInfo { .voiceNames = voiceNames, .numVoices = numVoices, .channels = strips, .numChannels = numVoices,
                                                      .firstVoice = bassDrum, .playsPads = false, .accentFirst = true };
} // namespace omega::rd9
