#pragma once

#include <Plugin/KnobSpec.h>

namespace omega::bassline
{
// The two bass line machines on one engine: the plain one with a distortion pedal in it, and the one with more knobs.
enum Model { plain, modded, numModels };
enum Where { inBoth, inPlain, inModded };
constexpr bool has (Model m, Where w) { return w == inBoth || (w == inPlain) == (m == plain); }

// Every panel knob of both, in one table the engine and the hosts' parameter lists are built from. What a machine has not
// got stays at its default, which is what the plain circuit does.
enum Knob
{
    tune, cutoff, resonance, envelope, decay, accent, tempo, volume,
    distortion, tone, level,
    softAttack, decayNormal, decayAccent, tracking, overdrive, slideTime, filterFm,
    numKnobs
};
using omega::Display;
struct KnobPlaceSpec { omega::KnobSpec spec; Where where; };
inline constexpr KnobPlaceSpec knobSpecs[numKnobs] =
{
    { { "tune",        "Tune",             -12.0f, 12.0f, 0.0f,   false, Display::plain }, inBoth }, // semitones
    { { "cutoff",      "Cutoff",             0.0f, 1.0f, 0.35f,   false, Display::percent }, inBoth },
    { { "resonance",   "Resonance",          0.0f, 1.0f, 0.6f,    false, Display::percent }, inBoth },
    { { "envelope",    "Envelope",           0.0f, 1.0f, 0.5f,    false, Display::percent }, inBoth },
    { { "decay",       "Decay",              0.0f, 1.0f, 0.4f,    false, Display::percent }, inBoth }, // the filter's on the plain one, the volume's on the other
    { { "accent",      "Accent",             0.0f, 1.0f, 0.6f,    false, Display::percent }, inBoth },
    { { "tempo",       "Tempo",             30.0f, 300.0f, 125.0f, true, Display::plain }, inBoth },
    { { "volume",      "Volume",             0.0f, 1.0f, 0.7f,    false, Display::percent }, inBoth },
    { { "distortion",  "Distortion",         0.0f, 1.0f, 0.5f,    false, Display::percent }, inPlain },
    { { "tone",        "Distortion Tone",    0.0f, 1.0f, 0.5f,    false, Display::percent }, inPlain },
    { { "level",       "Distortion Level",   0.0f, 1.0f, 0.5f,    false, Display::percent }, inPlain },
    { { "softAttack",  "Soft Attack",        0.0f, 1.0f, 0.0f,    false, Display::percent }, inModded },
    { { "decayNormal", "Decay Normal",       0.0f, 1.0f, 0.55f,   false, Display::percent }, inModded },
    { { "decayAccent", "Decay Accent",       0.0f, 1.0f, 0.41f,   false, Display::percent }, inModded },
    { { "tracking",    "Filter Tracking",    0.0f, 1.0f, 0.0f,    false, Display::percent }, inModded },
    { { "overdrive",   "Overdrive",          0.0f, 1.0f, 0.0f,    false, Display::percent }, inModded },
    { { "slideTime",   "Slide Time",         0.0f, 1.0f, 0.0f,    false, Display::percent }, inModded },
    { { "filterFm",    "Filter FM",          0.0f, 1.0f, 0.0f,    false, Display::percent }, inModded },
};

// Everything with positions. The first position of a slide switch is the left one, or the lowest.
enum Choice { waveform, group, mode, pattern, patternLast, distortionOn, subOn, subLevel, sweepSpeed, accentSweep, muffler, accentAll, clockSource, clockRate, numChoices };
struct ChoiceSpec { const char *id, *name; Where where; int initially, count; const char* labels[16]; };
inline constexpr ChoiceSpec choiceSpecs[numChoices] =
{
    { "waveform",     "Waveform",         inBoth, 0, 3, { "Saw", "Off", "Square" } }, // the plain one has no OFF
    { "group",        "Track / Pattern Group", inBoth, 0, 7, { "1 / I", "2 / I", "3 / II", "4 / II", "5 / III", "6 / III", "7 / IV" } },
    { "mode",         "Mode",             inBoth, 2, 4, { "Track Write", "Track Play", "Pattern Play", "Pattern Write" } },
    { "pattern",      "Pattern",          inBoth, 0, 16, { "1A", "2A", "3A", "4A", "5A", "6A", "7A", "8A", "1B", "2B", "3B", "4B", "5B", "6B", "7B", "8B" } },
    { "patternLast",  "Pattern Chain End", inBoth, 0, 9, { "None", "1", "2", "3", "4", "5", "6", "7", "8" } },
    { "distortionOn", "Distortion On",    inPlain, 0, 2, { "Off", "On" } },
    { "subOn",        "Sub Osc",          inModded, 0, 2, { "Off", "On" } },
    { "subLevel",     "Sub Osc Level",    inModded, 1, 3, { "Low", "Mid", "High" } },
    { "sweepSpeed",   "Accent Sweep Speed", inModded, 1, 3, { "Slow", "Normal", "Fast" } },
    { "accentSweep",  "Accent Sweep",     inModded, 2, 3, { "0: Off", "1: High Resonance", "2: Normal" } },
    { "muffler",      "Muffler",          inModded, 0, 3, { "0: Off", "1: Soft", "2: Softer" } },
    { "accentAll",    "Accent Every Step", inModded, 0, 2, { "Off", "On" } },
    { "clockSource",  "Clock Source",     inBoth, 1, 4, { "Internal", "USB (Song)", "MIDI", "Trig" } },
    { "clockRate",    "Clock Rate",       inBoth, 2, 4, { "1PPS", "2PPQ", "24PPQ", "48PPQ" } },
};
enum Wave { waveSaw, waveOff, waveSquare };
enum Mode { trackWrite, trackPlay, patternPlay, patternWrite };
} // namespace omega::bassline
