#pragma once

#include <Plugin/KnobSpec.h>

#include <array>

namespace omega::boomchick
{
// The sequencer's tracks, one a drum; the two hats share a voice.
enum Track { kickTrack, snareTrack, drum1Track, drum2Track, closedTrack, openTrack, numTracks };
inline constexpr int numSaves = 64, numSongs = 16, songLength = 32, stepsPerPage = 16;

// What the two drums can be bent by; the last three are the first three with noise on top.
enum FmWave { fmTriangle, fmSaw, fmSquare, fmNoise, fmTriangleNoise, fmSawNoise, fmSquareNoise, numFmWaves };

enum Knob
{
    kickPitch, kickDrive, kickDecay, kickLevel,
    snareTone, snareNoise, snareNoiseDecay, snareLevel,
    drum1FmPitch, drum1FmDepth, drum1Decay, drum1Pitch, drum1Sweep, drum1Shape, drum1Level,
    drum2FmPitch, drum2FmDepth, drum2Decay, drum2Pitch, drum2Sweep, drum2Shape, drum2Level,
    hatsPitch, hatsFilter, hatsDecay, hatsLevel, openLength,
    volume, tempo, numKnobs
};
inline constexpr int numDrumKnobs = drum2FmPitch - drum1FmPitch;

inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    { "kickPitch",       "Kick Pitch",        25.0f, 200.0f, 52.0f, true, omega::Display::hertz },
    { "kickDrive",       "Kick Drive",         0.0f, 1.0f, 0.2f, false, omega::Display::percent },
    { "kickDecay",       "Kick Decay",        0.02f, 1.5f, 0.18f, true, omega::Display::seconds },
    { "kickLevel",       "Kick Level",         0.0f, 1.0f, 0.75f, false, omega::Display::percent },
    { "snareTone",       "Snare Tone",        -1.0f, 1.0f, 0.0f, false, omega::Display::bipolarPercent },
    { "snareNoise",      "Snare Noise",        0.0f, 1.0f, 0.6f, false, omega::Display::percent },
    { "snareNoiseDecay", "Snare Noise Decay", 0.01f, 0.6f, 0.07f, true, omega::Display::seconds },
    { "snareLevel",      "Snare Level",        0.0f, 1.0f, 0.7f, false, omega::Display::percent },
    { "drum1FmPitch",    "Drum 1 FM Pitch",    1.0f, 4000.0f, 60.0f, true, omega::Display::hertz },
    { "drum1FmDepth",    "Drum 1 FM Depth",    0.0f, 1.0f, 0.0f, false, omega::Display::percent },
    { "drum1Decay",      "Drum 1 Decay",      0.01f, 2.0f, 0.15f, true, omega::Display::seconds },
    { "drum1Pitch",      "Drum 1 Pitch",      25.0f, 2500.0f, 110.0f, true, omega::Display::hertz },
    { "drum1Sweep",      "Drum 1 Sweep",      -1.0f, 1.0f, -0.25f, false, omega::Display::bipolarPercent },
    { "drum1Shape",      "Drum 1 Shape",       0.0f, 1.0f, 0.0f, false, omega::Display::percent },
    { "drum1Level",      "Drum 1 Level",       0.0f, 1.0f, 0.65f, false, omega::Display::percent },
    { "drum2FmPitch",    "Drum 2 FM Pitch",    1.0f, 4000.0f, 300.0f, true, omega::Display::hertz },
    { "drum2FmDepth",    "Drum 2 FM Depth",    0.0f, 1.0f, 0.3f, false, omega::Display::percent },
    { "drum2Decay",      "Drum 2 Decay",      0.01f, 2.0f, 0.1f, true, omega::Display::seconds },
    { "drum2Pitch",      "Drum 2 Pitch",      25.0f, 2500.0f, 330.0f, true, omega::Display::hertz },
    { "drum2Sweep",      "Drum 2 Sweep",      -1.0f, 1.0f, 0.0f, false, omega::Display::bipolarPercent },
    { "drum2Shape",      "Drum 2 Shape",       0.0f, 1.0f, 0.3f, false, omega::Display::percent },
    { "drum2Level",      "Drum 2 Level",       0.0f, 1.0f, 0.55f, false, omega::Display::percent },
    { "hatsPitch",       "Hats Pitch",         0.0f, 1.0f, 0.5f, false, omega::Display::percent },
    { "hatsFilter",      "Hats Filter",      800.0f, 14000.0f, 6000.0f, true, omega::Display::hertz },
    { "hatsDecay",       "Hats Decay",       0.005f, 0.4f, 0.03f, true, omega::Display::seconds },
    { "hatsLevel",       "Hats Level",         0.0f, 1.0f, 0.6f, false, omega::Display::percent },
    { "openLength",      "Open Hat Length",  0.005f, 0.5f, 0.12f, true, omega::Display::seconds },
    { "volume",          "Volume",             0.0f, 1.0f, 0.6f, false, omega::Display::percent },
    { "tempo",           "Tempo",             60.0f, 185.0f, 120.0f, false, omega::Display::bpm },
};
} // namespace omega::boomchick
