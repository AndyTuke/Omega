#pragma once

#include "Audio/LmDrumParams.h"

#include <algorithm>
#include <cmath>

// The original's analogue circuit as plain arithmetic, from the values on its diagrams (docs/lmdrum/design.md).
// Resistors in kilohms, voltages in volts, times in seconds.
namespace omega::lmdrum::circuit
{
constexpr double parallel (double a, double b) noexcept { return a * b / (a + b); }

// ---- Clocks. The oscillator chip runs 8 to 80 kHz for 0 to 5 V, in a straight line (its data sheet's graph, 0.01 uF).
// The tuning voltage is amplified by 1 + 30/47 and a CV jack adds to it volt for volt; 10k then meets the chip's own
// load of about 100k, and two diodes hold the result inside 0 to 5 V.
inline double tunedClockHz (double tuningVolts, double cvVolts) noexcept
{
    const double control = std::clamp ((tuningVolts * (1.0 + 30.0 / 47.0) + cvVolts) * 100.0 / 110.0, 0.0, 5.0);
    return 8000.0 + 72000.0 * control / 5.0;
}

// A 100k knob across 15 V, loaded by the 75k and 22k that divide it down.
inline double snareClockHz (double knob, double cvVolts) noexcept
{
    const double below = parallel (std::max (1.0e-6, 100.0 * knob), 97.0), above = 100.0 * (1.0 - knob);
    return tunedClockHz (15.0 * below / (below + above) * 22.0 / 97.0, cvVolts);
}

// A 100k knob with 390k above it.
inline double tomClockHz (double knob, double cvVolts) noexcept { return tunedClockHz (15.0 * 100.0 * knob / 490.0, cvVolts); }

// ---- The eight drums that share one converter. It visits each in turn, 32 ticks a round, and each one's holding
// capacitor is connected for a single tick, through 510 ohms and about 125 in the switch: too short to charge a big one
// fully, so the tambourine, cabasa, claps and cowbell are smoothed by it.
inline double settlingShare (double picofarads, double clockHz) noexcept
{
    return 1.0 - std::exp (-1.0 / (32.0 * clockHz) / (635.0 * picofarads * 1.0e-12));
}
constexpr double holdPicofarads (int channel) noexcept
{
    return channel == hiHatOut ? 330.0 : channel == bassOut || channel == rideOut || channel == crashOut ? 1000.0 : 2700.0;
}

// ---- The filters behind the bass and behind the toms and congas: four stages, no resonance. Each hit charges a
// capacitor for 5.6 ms (510k, 0.01 uF), which then empties with a 100 ms time constant (1M, 0.1 uF). That moves the
// control voltage from +50 mV, nearly shut, to -50 mV, wide open, and back; 25.2 mV is one factor of e.
constexpr double hitSeconds = 1.1 * 510.0e3 * 0.01e-6, filterOpenSeconds = 0.001, filterShutSeconds = 0.1;
constexpr double bassFilterPicofarads = 150.0, tomFilterPicofarads = 330.0;
inline double filterHz (double picofarads, double envelope) noexcept
{
    const double atZero = 0.9 / (6.283185307179586 * parallel (100.0, 1000.0) * 1.0e3 * picofarads * 1.0e-12);
    return atZero * std::exp ((100.0 * envelope - 50.0) / 25.2);
}

// ---- The hi-hat's amplifier follows a 1 uF capacitor: 1M empties it for the open hat, and for the closed one also 10k and the
// 100k DECAY knob.
inline double hatSeconds (bool open, double knob) noexcept
{
    return 1.0e-3 * (open ? 1000.0 : parallel (1000.0, 10.125 + 100.0 * knob));
}

// ---- How loud a hit is: the converter's reference, set by velocity squared. That puts the original's fixed levels on
// the way: its soft hits (3.3k against 10k, -12 dB) at half velocity, and the snare's medium and soft (-10 and about -22 dB)
// near 0.56 and 0.28.
constexpr float loudness (float velocity) noexcept { return velocity * velocity; }

// ---- One mixer channel: a resistor that sets the drum's place in the balance, a 5k slider, then 5.6k to each side with a
// 10k pan slider between them, its wiper to ground, and 15k into an amplifier with 33k across it.
constexpr double padKilohms (int channel) noexcept
{
    switch (channel)
    {
        case hiHatOut: case crashOut: case cowbellOut:    return 5.1;
        case rideOut: case cabasaOut: case tambourineOut: return 10.0;
        case clapsOut:                                    return 2.4;
        default:                                          return 0.0;
    }
}
struct Sides { double left, right; };
inline Sides mixerGains (int channel, double slider, double pan) noexcept // pan -1 to +1
{
    const double taper = (std::exp (3.2 * slider) - 1.0) / (std::exp (3.2) - 1.0); // an audio slider: a sixth of its track half way up
    const auto toGround = [] (double share) { return parallel (std::max (1.0e-9, 10.0 * share), 15.0); };
    const double left = toGround (0.5 - 0.5 * pan), right = toGround (0.5 + 0.5 * pan);
    const double below = parallel (std::max (1.0e-9, 5.0 * taper), parallel (5.6 + left, 5.6 + right)), above = padKilohms (channel) + 5.0 * (1.0 - taper);
    const double gain = below / (below + above) * 33.0 / 15.0;
    return { gain * left / (5.6 + left), gain * right / (5.6 + right) };
}
} // namespace omega::lmdrum::circuit
