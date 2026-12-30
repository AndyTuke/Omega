#pragma once

#include <Plugin/KnobSpec.h>
#include <Sequencer/Quantizer.h>

#include <array>

namespace omega::ab16
{
inline constexpr int numColumns = 8, numRows = 2, stepCount = numRows * numColumns; // steps 0 to 7 are row A, 8 to 15 row B

enum Knob { firstStep, speed = stepCount, duty, numKnobs };

using omega::Display;
constexpr omega::KnobSpec stepKnob (const char* id, const char* name, int semitone) // on a row at 2 V
{
    return { id, name, 0.0f, 1.0f, (float) semitone / 24.0f, false, Display::percent };
}
inline constexpr omega::KnobSpec knobSpecs[numKnobs] =
{
    stepKnob ("a1", "Step A1", 0),  stepKnob ("a2", "Step A2", 12), stepKnob ("a3", "Step A3", 3),  stepKnob ("a4", "Step A4", 7),
    stepKnob ("a5", "Step A5", 0),  stepKnob ("a6", "Step A6", 15), stepKnob ("a7", "Step A7", 10), stepKnob ("a8", "Step A8", 7),
    stepKnob ("b1", "Step B1", 12), stepKnob ("b2", "Step B2", 12), stepKnob ("b3", "Step B3", 15), stepKnob ("b4", "Step B4", 19),
    stepKnob ("b5", "Step B5", 12), stepKnob ("b6", "Step B6", 22), stepKnob ("b7", "Step B7", 19), stepKnob ("b8", "Step B8", 14),
    { "speed", "Speed", 30.0f, 300.0f, 120.0f, true, Display::bpm },
    { "duty", "Duty", 0.05f, 0.95f, 0.5f, false, Display::percent },
};

// SEQUENCER MODE, in the order of its places round the knob.
enum Mode { alternate, order, turn, parallel, cvDuty, cvSlide, dutyRandom, randomly, numModes };
enum Range { volt1, volts2, volts5, hertzPerVolt, numRanges }; // the last is eight volts
inline constexpr float rangeVolts[numRanges] = { 1.0f, 2.0f, 5.0f, 8.0f };
enum Behaviour { linear, minor, major, chroma, custom1, numBehaviours = custom1 + 4 };
inline constexpr int numCustomScales = 4;

// How long a step is, and how many steps a pulse at SYNC IN is worth: two in the first three, one in the others.
enum StepLength { quarter, eighth, sixteenth, numStepLengths };
inline constexpr int numSpeeds = 2 * numStepLengths;

// The notes of each scale, bit 0 its root; none for LINEAR. The family's natural minor goes by another name.
inline constexpr std::array<unsigned, 4> fixedScales { 0u, omega::scaleTable[(std::size_t) omega::Scale::hangDrum].noteMask,
                                                       omega::scaleTable[(std::size_t) omega::Scale::major].noteMask,
                                                       omega::scaleTable[(std::size_t) omega::Scale::chromatic].noteMask };
// What the four scales of one's own start as: minor pentatonic, major pentatonic, Dorian and harmonic minor.
inline constexpr std::array<unsigned, numCustomScales> ownScales { omega::detail::notes ({ 0, 3, 5, 7, 10 }), omega::detail::notes ({ 0, 2, 4, 7, 9 }),
                                                                   omega::detail::notes ({ 0, 2, 3, 5, 7, 9, 10 }), omega::detail::notes ({ 0, 2, 3, 5, 7, 8, 11 }) };
} // namespace omega::ab16
