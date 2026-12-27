#pragma once

#include <Plugin/DrumMachineInfo.h>
#include <Plugin/KnobSpec.h>

#include <array>

namespace omega::rs9
{
inline constexpr int numTracks = 10;

// note1 to note10: what each track sends, and listens to.
enum Knob { level, tempo, swing, chance, flam, note1, numKnobs = note1 + numTracks };

using omega::Display;

inline constexpr omega::KnobSpec knobSpecs[numKnobs] = {
    { "level",  "CV Level",      0.0f,   1.0f,   1.0f, false, Display::percent }, // of CV OUT, 0 to 5 V
    { "tempo",  "Tempo",        20.0f, 240.0f, 120.0f, false, Display::bpm },
    { "swing",  "Swing",         0.25f,  0.75f,  0.5f, false, Display::percent }, // where the second of each pair of steps falls: 50 % is straight, less is early
    { "chance", "Probability",   0.0f,   1.0f,   0.5f, false, Display::percent }, // of the steps marked with PROB
    { "flam",   "Flam",          0.0f,  24.0f,  10.0f, false, Display::integer, 1.0f },
    { "note1",  "Track 1 Note",  0.0f, 127.0f,  36.0f, false, Display::integer, 1.0f }, // the usual drum notes, so that any drum machine answers
    { "note2",  "Track 2 Note",  0.0f, 127.0f,  38.0f, false, Display::integer, 1.0f },
    { "note3",  "Track 3 Note",  0.0f, 127.0f,  45.0f, false, Display::integer, 1.0f },
    { "note4",  "Track 4 Note",  0.0f, 127.0f,  47.0f, false, Display::integer, 1.0f },
    { "note5",  "Track 5 Note",  0.0f, 127.0f,  50.0f, false, Display::integer, 1.0f },
    { "note6",  "Track 6 Note",  0.0f, 127.0f,  37.0f, false, Display::integer, 1.0f },
    { "note7",  "Track 7 Note",  0.0f, 127.0f,  39.0f, false, Display::integer, 1.0f },
    { "note8",  "Track 8 Note",  0.0f, 127.0f,  42.0f, false, Display::integer, 1.0f },
    { "note9",  "Track 9 Note",  0.0f, 127.0f,  46.0f, false, Display::integer, 1.0f },
    { "note10", "Track 10 Note", 0.0f, 127.0f,  49.0f, false, Display::integer, 1.0f },
};

// How long a trigger and its note last: so many milliseconds, or a share of the step.
struct TriggerTime { const char* name; float milliseconds, ofStep; };
inline constexpr std::array<TriggerTime, 7> triggerTimes {{ { "1 ms", 1, 0 }, { "2 ms", 2, 0 }, { "5 ms", 5, 0 }, { "10 ms", 10, 0 }, { "25 % of step", 0, 0.25f }, { "50 % of step", 0, 0.5f }, { "75 % of step", 0, 0.75f } }};
inline constexpr int usualTriggerTime = 3;

inline constexpr omega::DrumChannel tracks[numTracks] = {
    { "track1", "Track 1" }, { "track2", "Track 2" }, { "track3", "Track 3" }, { "track4", "Track 4" }, { "track5", "Track 5" },
    { "track6", "Track 6" }, { "track7", "Track 7" }, { "track8", "Track 8" }, { "track9", "Track 9" }, { "track10", "Track 10" } };
inline constexpr const char* trackNames[numTracks] = { "Track 1", "Track 2", "Track 3", "Track 4", "Track 5", "Track 6", "Track 7", "Track 8", "Track 9", "Track 10" };
inline constexpr omega::DrumMachineInfo machineInfo { .voiceNames = trackNames, .numVoices = numTracks, .channels = tracks, .numChannels = numTracks,
                                                      .firstVoice = 0, .sounds = false, .playsPads = false };
} // namespace omega::rs9
