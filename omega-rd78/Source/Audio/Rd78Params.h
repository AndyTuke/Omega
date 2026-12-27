#pragma once

#include <Plugin/KnobSpec.h>

namespace omega::rd78
{
enum Knob
{
    bassLevel, snareLevel, clapRimLevel, cymbalHatLevel, metallicLevel, maracasLevel, tambourineLevel, guiroLevel, claveBellLevel, bongoLevel,
    accent, balance, tempo, volume,
    numKnobs
};

using omega::Display;

// The tambourine and the guiro start at 0: in RHYTHM mode they play all the time, for whoever turns them up.
inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    { "bassLevel",       "Bass Drum",             0.0f,  1.0f,   0.7f,   false, Display::percent },
    { "snareLevel",      "Snare Drum",            0.0f,  1.0f,   0.7f,   false, Display::percent },
    { "clapRimLevel",    "Clap and Rim Shot",     0.0f,  1.0f,   0.7f,   false, Display::percent },
    { "cymbalHatLevel",  "Cymbal and Hi-Hat",     0.0f,  1.0f,   0.7f,   false, Display::percent },
    { "metallicLevel",   "Metallic Beat",         0.0f,  1.0f,   0.4f,   false, Display::percent },
    { "maracasLevel",    "Maracas",               0.0f,  1.0f,   0.7f,   false, Display::percent },
    { "tambourineLevel", "Tambourine",            0.0f,  1.0f,   0.0f,   false, Display::percent },
    { "guiroLevel",      "Guiro",                 0.0f,  1.0f,   0.0f,   false, Display::percent },
    { "claveBellLevel",  "Clave and Cow Bell",    0.0f,  1.0f,   0.7f,   false, Display::percent },
    { "bongoLevel",      "Conga and Bongos",      0.0f,  1.0f,   0.7f,   false, Display::percent },
    { "accent",          "Accent",                0.0f,  1.0f,   0.5f,   false, Display::percent },
    { "balance",         "Balance",               0.0f,  1.0f,   0.5f,   false, Display::percent }, // 0 bass drum, 1 cymbals, hi-hat and maracas
    { "tempo",           "Tempo",                 40.0f, 300.0f, 120.0f, true,  Display::bpm },
    { "volume",          "Volume",                0.0f,  1.0f,   0.7f,   false, Display::percent },
};
} // namespace omega::rd78
