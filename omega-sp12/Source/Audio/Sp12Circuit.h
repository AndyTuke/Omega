#pragma once

#include <algorithm>
#include <array>
#include <cmath>

// The original's circuit as plain arithmetic, from the values on its diagrams (docs/sp12/design.md).
// Resistors in kilohms, times in seconds.
namespace omega::sp12::circuit
{
// A 20 MHz crystal, divided by three and by 256: every one of the eight channels gets a new value this often.
inline constexpr double machineRate = 20.0e6 / 3.0 / 256.0;
inline constexpr int numChannels = 8;

// The converter has 12 bits. A second one of 8 bits behind it sets how loud, and the processor looks after it 833 times a second.
constexpr float twelveBits (float v) noexcept
{
    const float scaled = v * 2048.0f;
    const int whole = (int) (scaled + (scaled < 0.0f ? -0.5f : 0.5f));
    return (float) std::clamp (whole, -2048, 2047) / 2048.0f;
}
inline constexpr double levelStepSeconds = 0.0012;

// ---- Channels 1 and 2: a 2044 with three stages of 0.01 uF and a quick fourth of 820 pF, its resonance pin left open. A blow
// empties a capacitor through a diode, which opens the filter wide, and 30k fills it again. It is trimmed to ring at 1.3 kHz at
// rest, which puts the three slow stages at 823 Hz.
inline constexpr double restingHz = 823.0, quickStage = 0.01 / 0.00082;
inline constexpr double restingVolts = 15.0 * 15.38 / 45.38, emptiedVolts = 0.75;
inline constexpr double refillSeconds = 30.0e3 * 15.38 / 45.38 * 10.0e-6, emptyingSeconds = 0.0010;
inline double dynamicHz (double volts) noexcept
{
    constexpr double atThePin = 0.390 / 15.38, perOctave = 0.018;
    return restingHz * std::exp2 ((restingVolts - volts) * atThePin / perOctave);
}

// ---- Channels 3 to 6: one plain pole and two op-amp stages, which lean on each other. Each channel has its own resistors, so
// they close at 8.0, 9.7, 11.6 and 12.6 kHz. 7 and 8 have nothing, and let the steps through.
struct FixedFilterParts { double in, second, third, fourth, fifth; };
inline constexpr FixedFilterParts fixedFilters[4] = {
    { 7.5, 3.6, 6.2, 6.2, 6.2 }, { 6.2, 3.0, 5.1, 5.1, 5.1 }, { 5.1, 2.4, 4.3, 4.3, 4.3 }, { 4.3, 2.2, 3.9, 3.9, 3.9 } };
inline constexpr double firstFarads = 4700.0e-12, feedbackFarads = 0.01e-6, groundFarads = 1000.0e-12;
} // namespace omega::sp12::circuit
