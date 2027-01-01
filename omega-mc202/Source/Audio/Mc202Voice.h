#pragma once

#include "Audio/Mc202Params.h"

#include <Audio/AdsrEnvelope.h>
#include <Audio/DcBlocker.h>
#include <Audio/Drift.h>
#include <Audio/OtaLadder.h>
#include <Audio/SmoothedKnobs.h>
#include <Audio/SwitchFade.h>

#include <array>

namespace omega::mc202
{
// One oscillator with its divider: a sawtooth, a pulse whose width moves, and a square or pulse one or two octaves down that
// never leaves it. Its corners are smoothed over the two samples beside them.
class Mc202Oscillator
{
public:
    void prepare (double newSampleRate) noexcept { sampleRate = newSampleRate; phase = 0.0; }
    void next (double hz, double width) noexcept;
    float getSaw() const noexcept { return saw; }
    float getPulse() const noexcept { return pulse; }
    const std::array<float, 3>& getSubs() const noexcept { return subs; } // in the switch's order
private:
    static double corner (double at, double step) noexcept;
    static float square (double at, double step, double width) noexcept;
    double sampleRate = 96000.0, phase = 0.0; // counts four of its own cycles, one of the lowest sub's
    float saw = 0.0f, pulse = 0.0f;
    std::array<float, 3> subs {};
};

// The whole sound, worked out from the values in Roland's service notes (docs/mc202/design.md, "Voice"). No JUCE.
class Mc202Voice
{
public:
    using Knobs = std::array<float, numKnobs>;
    struct Note { float volts = 2.0f; bool gate = false, accented = false, accentsFilter = false; }; // 0 V is the C of 65.4 Hz

    void prepare (double engineSampleRate) noexcept;
    float next (const Knobs&, const std::array<int, numChoices>&, const Note&, float bendOctaves) noexcept;

    // For the panel and the tests.
    bool lfoIsUp() const noexcept { return lfoTriangle > 0.0f; }
    double pitchHz() const noexcept { return hertz; }
    float envelope() const noexcept { return level / peakVolts; }
    float loudness() const noexcept { return loud; } // 1: an unaccented note at the envelope's top

    // A slider of Japan's "A" taper: 15 % of its resistance half way up.
    static float taperA (float at) noexcept;
    static constexpr float peakVolts = 4.0f; // where the envelope turns

private:
    double sampleRate = 96000.0;
    Mc202Oscillator oscillator;
    Drift drift;
    OtaLadder filter;
    AdsrEnvelope env;
    DcBlocker beforeAmp;
    std::array<SwitchFade, 3> widthFades, subFades;
    SwitchFade gateFade, accentFilterFade;
    double lfoPhase = 0.0, hertz = 0.0, octave = 0.0;
    float lfoTriangle = 0.0f, delayCharge = 1.0f, level = 0.0f, loud = 0.0f, accentVolts = 0.0f, gateCharge = 0.0f, smoothedAmp = 0.0f, rounded = 0.0f;
    float accentShare = 0.01f, gateUp = 0.01f, gateDown = 0.001f, outShare = 0.3f, rangeShare = 0.1f, widthAt = 0.5f, widthShare = 0.1f;
    bool gateBefore = false, firstSample = true;
    int controlCounter = 0;
};
} // namespace omega::mc202
