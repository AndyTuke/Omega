#pragma once

#include <Plugin/KnobSpec.h>

namespace omega::bq10
{
inline constexpr int numColumns = 8, numRows = 3;

// Every knob, in one table the engine and the host's parameter list are both built from. The three rows come first, each
// knob from nothing to the volts its row's switch gives.
enum Knob { rowA, rowB = rowA + numColumns, rowC = rowB + numColumns, clockRate = rowC + numColumns, portamentoA, portamentoB, duty,
            logFrequency, logWidth, antilogFrequency, antilogWidth, addLevel1, addLevel2, numKnobs };

using omega::Display;
constexpr omega::KnobSpec share (const char* id, const char* name, float at) { return { id, name, 0.0f, 1.0f, at, false, Display::percent }; }
constexpr float note (int semitone) { return (float) semitone / 24.0f; } // on a row at 2 V
inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    share ("a1", "Step A1", note (0)),  share ("a2", "Step A2", note (12)), share ("a3", "Step A3", note (3)),  share ("a4", "Step A4", note (7)),
    share ("a5", "Step A5", note (0)),  share ("a6", "Step A6", note (15)), share ("a7", "Step A7", note (10)), share ("a8", "Step A8", note (7)),
    share ("b1", "Step B1", note (0)),  share ("b2", "Step B2", note (12)), share ("b3", "Step B3", note (5)),  share ("b4", "Step B4", note (8)),
    share ("b5", "Step B5", note (0)),  share ("b6", "Step B6", note (17)), share ("b7", "Step B7", note (12)), share ("b8", "Step B8", note (10)),
    share ("c1", "Step C1", 0.2f),      share ("c2", "Step C2", 0.6f),      share ("c3", "Step C3", 0.4f),      share ("c4", "Step C4", 0.8f),
    share ("c5", "Step C5", 0.2f),      share ("c6", "Step C6", 1.0f),      share ("c7", "Step C7", 0.6f),      share ("c8", "Step C8", 0.4f),
    { "clockRate", "Clock Generator", 20.0f, 500.0f, 120.0f, true, Display::plain }, // beats a minute, four steps to each
    share ("portamentoA", "Portamento A", 0.0f), share ("portamentoB", "Portamento B", 0.0f),
    { "duty", "Duty", 0.1f, 0.9f, 0.5f, false, Display::percent },
    share ("logFrequency", "Log Amp Frequency", 0.5f), share ("logWidth", "Log Amp Width", 0.5f),
    share ("antilogFrequency", "Antilog Amp Frequency", 0.5f), share ("antilogWidth", "Antilog Amp Width", 0.5f),
    share ("addLevel1", "Adding Amp Level 1", 0.0f), share ("addLevel2", "Adding Amp Level 2", 0.0f),
};

// SEQUENCE MODE, in the order of its places round the knob. The two STEPPED ones wait for STEP.
enum Mode { loopReverseStepped, continuousReverse, threeChannel, stepped, continuous, single, alternate, randomly, numModes };
enum Range { volt1, volts2, volts5, hertzPerVolt, numRanges }; // the last is eight volts
inline constexpr float rangeVolts[numRanges] = { 1.0f, 2.0f, 5.0f, 8.0f };
} // namespace omega::bq10
