#pragma once

#include "Sequencer/DrumtraksMemory.h"

#include <Plugin/KnobSpec.h>

namespace omega::drumtraks
{
// Each drum has a volume and a tuning of its own, 0 to 15, and the panel two knobs that turn those of one drum at a time.
enum Knob { firstVolume = 0, firstTuning = numDrums, tempo = 2 * (int) numDrums, metronome, volume, numKnobs };

using omega::Display;
inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    { "bassVolume",        "Bass Volume",         0.0f, 15.0f, 13.0f, false, Display::integer, 1.0f },
    { "snareVolume",       "Snare Volume",        0.0f, 15.0f, 13.0f, false, Display::integer, 1.0f },
    { "rimVolume",         "Rim Volume",          0.0f, 15.0f, 11.0f, false, Display::integer, 1.0f },
    { "tom1Volume",        "Tom 1 Volume",        0.0f, 15.0f, 12.0f, false, Display::integer, 1.0f },
    { "tom2Volume",        "Tom 2 Volume",        0.0f, 15.0f, 12.0f, false, Display::integer, 1.0f },
    { "crashVolume",       "Crash Volume",        0.0f, 15.0f, 15.0f, false, Display::integer, 1.0f },
    { "rideVolume",        "Ride Volume",         0.0f, 15.0f, 14.0f, false, Display::integer, 1.0f },
    { "closedHatVolume",   "Closed Hi-Hat Volume", 0.0f, 15.0f, 10.0f, false, Display::integer, 1.0f },
    { "openHatVolume",     "Open Hi-Hat Volume",  0.0f, 15.0f, 10.0f, false, Display::integer, 1.0f },
    { "clapsVolume",       "Claps Volume",        0.0f, 15.0f, 12.0f, false, Display::integer, 1.0f },
    { "tambourineVolume",  "Tambourine Volume",   0.0f, 15.0f, 11.0f, false, Display::integer, 1.0f },
    { "cowbellVolume",     "Cowbell Volume",      0.0f, 15.0f, 10.0f, false, Display::integer, 1.0f },
    { "cabasaVolume",      "Cabasa Volume",       0.0f, 15.0f, 11.0f, false, Display::integer, 1.0f },
    { "bassTuning",        "Bass Tuning",         0.0f, 15.0f,  7.0f, false, Display::integer, 1.0f },
    { "snareTuning",       "Snare Tuning",        0.0f, 15.0f,  8.0f, false, Display::integer, 1.0f },
    { "rimTuning",         "Rim Tuning",          0.0f, 15.0f,  8.0f, false, Display::integer, 1.0f },
    { "tom1Tuning",        "Tom 1 Tuning",        0.0f, 15.0f,  8.0f, false, Display::integer, 1.0f },
    { "tom2Tuning",        "Tom 2 Tuning",        0.0f, 15.0f,  4.0f, false, Display::integer, 1.0f },
    { "crashTuning",       "Crash Tuning",        0.0f, 15.0f,  8.0f, false, Display::integer, 1.0f },
    { "rideTuning",        "Ride Tuning",         0.0f, 15.0f,  8.0f, false, Display::integer, 1.0f },
    { "closedHatTuning",   "Closed Hi-Hat Tuning", 0.0f, 15.0f,  8.0f, false, Display::integer, 1.0f },
    { "openHatTuning",     "Open Hi-Hat Tuning",  0.0f, 15.0f,  8.0f, false, Display::integer, 1.0f },
    { "clapsTuning",       "Claps Tuning",        0.0f, 15.0f,  8.0f, false, Display::integer, 1.0f },
    { "tambourineTuning",  "Tambourine Tuning",   0.0f, 15.0f,  8.0f, false, Display::integer, 1.0f },
    { "cowbellTuning",     "Cowbell Tuning",      0.0f, 15.0f,  6.0f, false, Display::integer, 1.0f },
    { "cabasaTuning",      "Cabasa Tuning",       0.0f, 15.0f,  8.0f, false, Display::integer, 1.0f },
    { "tempo",             "Tempo",               40.0f, 250.0f, 100.0f, true, Display::bpm },
    { "metronome",         "Metronome Volume",    0.0f, 1.0f, 0.5f, false, Display::percent },
    { "volume",            "Master Volume",       0.0f, 1.0f, 0.75f, false, Display::percent },
};

inline constexpr const char* drumNames[numDrums] = {
    "Bass", "Snare", "Rim", "Tom 1", "Tom 2", "Crash", "Ride", "Closed Hi-Hat", "Open Hi-Hat", "Claps", "Tambourine", "Cowbell", "Cabasa" };
} // namespace omega::drumtraks
