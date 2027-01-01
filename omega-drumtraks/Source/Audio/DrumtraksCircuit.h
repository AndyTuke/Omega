#pragma once

#include "Sequencer/DrumtraksMemory.h"

#include <Audio/ResonantLowPass.h>

#include <algorithm>
#include <array>
#include <cmath>

// The original's circuit as plain arithmetic, from the values on its diagrams (docs/drumtraks/design.md).
// Resistors in kilohms, voltages in volts, times in seconds.
namespace omega::drumtraks::circuit
{
// Each channel has a counter, a converter and an output, and sounds one drum at a time.
inline constexpr int numChannels = 6;
constexpr int channelOf (int drum) noexcept
{
    constexpr int channels[numDrums] = { 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 5, 5 };
    return channels[drum];
}

// ---- The clocks: half a 556 each. Its capacitor fills through one resistor up to the control pin's voltage and empties
// through 1k to half of that. The tuning voltage reaches the pin through a resistor of its own, against the chip's divider
// (5k to +5 V, 10k to ground), so a lower one is a shorter way to go and a faster clock.
struct Timer { double series, charge, nanofarads; };
inline constexpr Timer timers[numChannels] = {
    { 3.92, 13.0, 3.9 }, { 3.92, 15.0, 2.7 }, { 1.0, 13.0, 8.2 }, { 0.715, 15.0, 3.9 }, { 3.92, 15.0, 3.9 }, { 1.0, 15.0, 3.9 } };

inline double clockHz (const Timer& t, double volts) noexcept
{
    const double top = (5.0 / 5.0 + volts / t.series) / (1.0 / 5.0 + 1.0 / 10.0 + 1.0 / t.series);
    const double rests = 5.0 / (1.0 + t.charge), through = t.charge / (1.0 + t.charge);
    const double fills = t.charge * std::log ((5.0 - 0.5 * top) / (5.0 - top));
    const double empties = through * std::log ((top - rests) / std::max (0.02, 0.5 * top - rests));
    return 1.0e6 / (t.nanofarads * (fills + empties));
}

// The voltage for a clock, from the table in the original's program, which is not ours to copy: for each drum the slowest and
// the fastest clock that recordings of the original show, with sixteen even steps of voltage between them.
struct Span { double slowest, fastest; };
inline constexpr Span spans[numDrums] = {
    { 16000.0, 32000.0 }, { 20200.0, 46000.0 }, { 20200.0, 38500.0 }, { 5600.0, 26000.0 }, { 5600.0, 26000.0 }, { 9500.0, 45000.0 }, { 10000.0, 47000.0 },
    { 24800.0, 47000.0 }, { 24800.0, 47000.0 }, { 11000.0, 27000.0 }, { 11000.0, 29000.0 }, { 9500.0, 44000.0 }, { 20000.0, 46000.0 } };

inline double voltsFor (const Timer& t, double hz) noexcept
{
    double low = 0.0, high = 5.0;
    for (int i = 0; i < 40; ++i)
    {
        const double middle = 0.5 * (low + high);
        (clockHz (t, middle) > hz ? low : high) = middle;
    }
    return 0.5 * (low + high);
}
inline double tuningVolts (int drum, double tuning) noexcept
{
    const auto& t = timers[channelOf (drum)];
    const double slow = voltsFor (t, spans[drum].slowest), fast = voltsFor (t, spans[drum].fastest);
    return slow + (fast - slow) * tuning / topSetting;
}
inline double drumClockHz (int drum, double tuning) noexcept { return clockHz (timers[channelOf (drum)], tuningVolts (drum, tuning)); }

// ---- How loud: 255 units are 5 V at the converter. Accent adds 80 to a volume's 11 a step, which is 3.4 dB at the top.
constexpr int unitsFor (int volume, bool accented, int songChange) noexcept
{
    const int step = std::clamp (volume + songChange, 0, topSetting);
    return 11 * step + (accented && step > 0 ? 80 : 0);
}

// ---- The closing filter of the bass and the toms: four stages of a 3320, 100k and 150 pF, no resonance. A transistor empties
// its capacitor at the blow; after 64 bytes that is let go, 4.7k fills it again and the filter closes on the hiss behind.
// The tuning voltage closes it too, so a drum tuned down is duller.
constexpr double envelopeFarads = 6.8e-6, emptyingAmps = 18.0e-3;
constexpr int bytesUntilClosing = 64;
struct FilterControl
{
    double rest, seconds;      // where the capacitor is going, and how fast
    double perVolt, offset;    // what it puts on the control pin, and what is there without it
};
inline FilterControl filterControl (int channel, double tuning) noexcept
{
    if (channel == 0)
    {
        const double pin = 1.0 / (1.0 / 1.8 + 1.0 / 3000.0 + 1.0 / 100.0 + 1.0 / 150.0);
        const double node = 1.0 / (1.0 / 4.7 + 1.0 / 101.8);
        return { 5.0 / 4.7 * node, node * 1.0e3 * envelopeFarads, pin / 100.0, pin * (tuning / 150.0 - 15.0 / 3000.0) };
    }
    const double node = 1.0 / (1.0 / 4.7 + 1.0 / 15.0 + 1.0 / 101.8);
    return { (5.0 / 4.7 + tuning / 15.0) * node, node * 1.0e3 * envelopeFarads, 1.8 / 101.8, 0.0 };
}
inline double filterHz (double pinVolts) noexcept
{
    constexpr double atZero = 0.9 / (6.283185307179586 * 100.0e3 * 150.0e-12); // 0.9: the stage's output resistance
    return atZero * std::exp (-pinVolts / 0.0252);
}

// ---- The other channels' filters: two op-amp stages with two poles, one plain pole, and one across the converter's amplifier.
inline ResonantLowPass::Corner snareFilter() noexcept { return ResonantLowPass::sallenKey (2000.0, 2000.0, 0.01e-6, 0.0047e-6); }
inline ResonantLowPass::Corner hatFilter() noexcept { return ResonantLowPass::sallenKey (2700.0, 2700.0, 0.01e-6, 0.0047e-6); }
constexpr double cymbalPoleHz = 1.0 / (6.283185307179586 * 510.0 * 1000.0e-12), percussionPoleHz = 1.0 / (6.283185307179586 * 2400.0 * 0.033e-6);

// ---- What each converter makes of its volume voltage: the cymbals' reaches it through 43k where the others have 10k, and the
// bass has an amplifier behind it.
inline constexpr double channelGain[numChannels] = { 62.0 / 47.0, 1.0, 1.0, 10.0 / 43.0, 10.0 / 11.0, 1.0 };

// ---- The hi-hat's volume goes by way of a capacitor: a diode fills it, and a transistor holds the diode shut after 64 bytes of
// the closed one, which then dies away with the capacitor. The time is the recordings', shorter than the drawing's 2.2M.
inline double hatVolts (double volumeVolts) noexcept { return (volumeVolts * 36.0 + 5.0 * 24.0) / 60.0 - 0.6; }
constexpr double hatOffsetVolts = 15.0 * 11.0 / 510.0, closedHatSeconds = 0.045, hatEndSeconds = 0.0006;
} // namespace omega::drumtraks::circuit
