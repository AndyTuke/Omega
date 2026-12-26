#pragma once

#include <Plugin/KnobSpec.h>

namespace omega::lmdrum
{
// The mixer's sliders, in the panel's order: each has its own output jack.
enum Channel
{
    bassOut, snareOut, sidestickOut, hiHatOut, hiTomOut, midTomOut, loTomOut, rideOut, crashOut,
    cabasaOut, tambourineOut, hiCongaOut, loCongaOut, cowbellOut, clapsOut,
    numChannels
};

// What can be played. The two hi-hats are one recording and one slider.
enum Voice
{
    bass, snare, sidestick, closedHat, openHat, hiTom, midTom, loTom, ride, crash,
    cabasa, tambourine, hiConga, loConga, cowbell, claps,
    numVoices
};

enum Knob
{
    // The first knobs are the sliders, so a Channel is also its slider's number, and firstPan + channel its pan's.
    firstPan = numChannels,
    snareTune = firstPan + numChannels, hiTomTune, midTomTune, loTomTune, hiCongaTune, loCongaTune, hatDecay, drumClock, volume,
    tempo, swing, clickLevel,
    numKnobs
};

using omega::Display;

inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    { "bassLevel",       "Bass Level",       0.0f,     1.0f,     0.75f,    false, Display::percent },
    { "snareLevel",      "Snare Level",      0.0f,     1.0f,     0.75f,    false, Display::percent },
    { "sidestickLevel",  "Sidestick Level",  0.0f,     1.0f,     0.65f,    false, Display::percent },
    { "hiHatLevel",      "Hi-Hat Level",     0.0f,     1.0f,     0.65f,    false, Display::percent },
    { "hiTomLevel",      "Hi Tom Level",     0.0f,     1.0f,     0.75f,    false, Display::percent },
    { "midTomLevel",     "Mid Tom Level",    0.0f,     1.0f,     0.75f,    false, Display::percent },
    { "loTomLevel",      "Lo Tom Level",     0.0f,     1.0f,     0.75f,    false, Display::percent },
    { "rideLevel",       "Ride Level",       0.0f,     1.0f,     0.9f,     false, Display::percent },
    { "crashLevel",      "Crash Level",      0.0f,     1.0f,     0.85f,    false, Display::percent },
    { "cabasaLevel",     "Cabasa Level",     0.0f,     1.0f,     1.0f,     false, Display::percent },
    { "tambourineLevel", "Tambourine Level", 0.0f,     1.0f,     1.0f,     false, Display::percent },
    { "hiCongaLevel",    "Hi Conga Level",   0.0f,     1.0f,     0.70f,    false, Display::percent },
    { "loCongaLevel",    "Lo Conga Level",   0.0f,     1.0f,     0.70f,    false, Display::percent },
    { "cowbellLevel",    "Cowbell Level",    0.0f,     1.0f,     0.70f,    false, Display::percent },
    { "clapsLevel",      "Claps Level",      0.0f,     1.0f,     0.85f,    false, Display::percent },
    { "bassPan",           "Bass Pan",         -1.0f,    1.0f,     0.0f,     false, Display::bipolarPercent },
    { "snarePan",          "Snare Pan",        -1.0f,    1.0f,     0.0f,     false, Display::bipolarPercent },
    { "sidestickPan",      "Sidestick Pan",    -1.0f,    1.0f,     0.0f,     false, Display::bipolarPercent },
    { "hiHatPan",          "Hi-Hat Pan",       -1.0f,    1.0f,     0.0f,     false, Display::bipolarPercent },
    { "hiTomPan",          "Hi Tom Pan",       -1.0f,    1.0f,     0.0f,     false, Display::bipolarPercent },
    { "midTomPan",         "Mid Tom Pan",      -1.0f,    1.0f,     0.0f,     false, Display::bipolarPercent },
    { "loTomPan",          "Lo Tom Pan",       -1.0f,    1.0f,     0.0f,     false, Display::bipolarPercent },
    { "ridePan",           "Ride Pan",         -1.0f,    1.0f,     0.0f,     false, Display::bipolarPercent },
    { "crashPan",          "Crash Pan",        -1.0f,    1.0f,     0.0f,     false, Display::bipolarPercent },
    { "cabasaPan",         "Cabasa Pan",       -1.0f,    1.0f,     0.0f,     false, Display::bipolarPercent },
    { "tambourinePan",     "Tambourine Pan",   -1.0f,    1.0f,     0.0f,     false, Display::bipolarPercent },
    { "hiCongaPan",        "Hi Conga Pan",     -1.0f,    1.0f,     0.0f,     false, Display::bipolarPercent },
    { "loCongaPan",        "Lo Conga Pan",     -1.0f,    1.0f,     0.0f,     false, Display::bipolarPercent },
    { "cowbellPan",        "Cowbell Pan",      -1.0f,    1.0f,     0.0f,     false, Display::bipolarPercent },
    { "clapsPan",          "Claps Pan",        -1.0f,    1.0f,     0.0f,     false, Display::bipolarPercent },
    { "snareTune",       "Snare Tune",       0.0f,     1.0f,     0.35f,    false, Display::percent }, // the sidestick's too
    { "hiTomTune",       "Hi Tom Tune",      0.0f,     1.0f,     0.52f,    false, Display::percent },
    { "midTomTune",      "Mid Tom Tune",     0.0f,     1.0f,     0.40f,    false, Display::percent },
    { "loTomTune",       "Lo Tom Tune",      0.0f,     1.0f,     0.30f,    false, Display::percent },
    { "hiCongaTune",     "Hi Conga Tune",    0.0f,     1.0f,     0.50f,    false, Display::percent },
    { "loCongaTune",     "Lo Conga Tune",    0.0f,     1.0f,     0.36f,    false, Display::percent },
    { "hatDecay",        "Hi-Hat Decay",     0.0f,     1.0f,     0.35f,    false, Display::percent }, // of the closed one
    { "drumClock",       "Drum Clock",       15000.0f, 60000.0f, 35000.0f, true,  Display::hertz },   // a trimmer inside the original: every drum with no tuning of its own
    { "volume",          "Volume",           0.0f,     1.0f,     0.7f,     false, Display::percent },
    { "tempo",           "Tempo",            20.0f,    240.0f,   110.0f,   false, Display::bpm },
    { "swing",           "Swing",            0.5f,     0.75f,    0.5f,     false, Display::percent }, // where the second of each pair of steps falls: 50 % is straight
    { "clickLevel",      "Click Level",      0.0f,     1.0f,     0.5f,     false, Display::percent },
};
} // namespace omega::lmdrum
