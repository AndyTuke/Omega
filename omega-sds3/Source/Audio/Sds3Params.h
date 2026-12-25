#pragma once

#include <Plugin/KnobSpec.h>

namespace omega::sds3
{
inline constexpr int numDrums = 4;

// One drum channel's knobs, in the order they repeat for each channel in Knob.
enum DrumKnob { click, decay, bend, pitch, balance, effect, sensitivity, level, knobsPerDrum };

// Every knob and fader: four channels of DrumKnob, then the shared ones.
enum Knob { overallPitch = numDrums * knobsPerDrum, lfoRate, runTime, output, numKnobs };

constexpr int drumKnob (int drum, DrumKnob knob) noexcept { return drum * knobsPerDrum + knob; }

using omega::Display;

// Defaults are a playable kit: a low, a middle and a high tom, and a noise snare.
#define OMEGA_SDS3_DRUM(n, clickAt, decayAt, bendAt, pitchAt, balanceAt)                                                    \
    { "drum." #n ".click",       "Channel " #n " Impact Click",    0.0f,  1.0f,     clickAt,   false, Display::percent },   \
    { "drum." #n ".decay",       "Channel " #n " Decay Time",      0.05f, 7.0f,     decayAt,   true,  Display::seconds },   \
    { "drum." #n ".bend",        "Channel " #n " Bend Level",      0.0f,  1.0f,     bendAt,    false, Display::percent },   \
    { "drum." #n ".pitch",       "Channel " #n " Pitch",           15.0f, 30000.0f, pitchAt,   true,  Display::hertz },     \
    { "drum." #n ".balance",     "Channel " #n " Noise / Tone",    0.0f,  1.0f,     balanceAt, false, Display::percent },   \
    { "drum." #n ".effect",      "Channel " #n " Effect Range",    0.0f,  1.0f,     0.0f,      false, Display::percent },   \
    { "drum." #n ".sensitivity", "Channel " #n " Mic Sensitivity", 0.0f,  1.0f,     0.5f,      false, Display::percent },   \
    { "drum." #n ".level",       "Channel " #n " Level",           0.0f,  1.0f,     0.8f,      false, Display::percent }

inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    OMEGA_SDS3_DRUM (1, 0.35f, 0.45f, 0.35f, 55.0f, 1.0f),
    OMEGA_SDS3_DRUM (2, 0.40f, 0.30f, 0.20f, 190.0f, 0.35f),
    OMEGA_SDS3_DRUM (3, 0.25f, 0.70f, 0.35f, 110.0f, 0.92f),
    OMEGA_SDS3_DRUM (4, 0.25f, 0.55f, 0.35f, 175.0f, 0.92f),
    { "overallPitch", "Overall Pitch", -2.0f, 2.0f,  0.0f, false, Display::plain },
    { "lfoRate",      "LFO Rate",       0.0f, 1.0f,  0.5f, false, Display::percent }, // of whichever range is chosen
    { "runTime",      "Run Time",       0.01f, 3.0f, 0.2f, true,  Display::seconds },
    { "output",       "Output Level",   0.0f, 1.0f,  0.7f, false, Display::percent },
};
#undef OMEGA_SDS3_DRUM
} // namespace omega::sds3
