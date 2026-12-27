#pragma once

#include "Audio/BmxParams.h"

#include <algorithm>
#include <cmath>

// The original's voice card as plain arithmetic, from the values on its diagrams and on real cards (docs/bmx/design.md).
// Resistors in kilohms, capacitors in microfarads, voltages in volts, times in seconds.
namespace omega::bmx::circuit
{
// ---- What differs from card to card
struct Parts
{
    double clockHz;           // with TUNE in the middle
    double hold;              // from the envelope to the converter
    double upperTwo, topOnly; // the resistors that turn a pad down: one for the top two pads, one more for the top one; 0 for none
    bool bright;              // its filter
};
inline constexpr Parts parts[numCards] = {
    { 32000.0, 2.7, 0.75, 0.047, false }, { 29800.0, 2.7, 1.5, 0.015, true }, { 19900.0, 3.6, 6.8, 0.0, true }, { 25700.0, 2.7, 0.0, 0.0, false },
    { 25700.0, 2.7, 0.0, 0.0, false },    { 19900.0, 2.7, 0.68, 0.1, true },  { 19900.0, 2.7, 1.5, 0.03, true }, { 18000.0, 2.7, 1.5, 0.03, false } };

constexpr double diodeVolts = 0.5, logicKilohms = 0.4; // in the way of every switched resistor
constexpr double fullVolts = 5.0 - 2.0 * 0.65;         // the envelope, after a diode and a transistor
constexpr double converterKilohms = 5.6;

// ---- The voltage that sets how loud the converter is. The envelope pushes through `hold`; the switched resistors pull.
struct Divider
{
    double open, pulled, lift; // volts out per volt of envelope without the resistors and with them, and what the diodes add

    constexpr double at (double envelopeVolts) const noexcept
    {
        const double v = open * envelopeVolts;
        return v <= diodeVolts ? v : std::max (diodeVolts, pulled * envelopeVolts + lift);
    }
};
constexpr Divider dividerFor (int voice) noexcept
{
    const auto& p = parts[cardOf (voice)];
    const double through = 1.0 / p.hold, base = through + 1.0 / converterKilohms;
    double pull = 0.0;
    if (p.upperTwo > 0.0 && rowOf (voice) <= 1) pull += 1.0 / (p.upperTwo + logicKilohms);
    if (p.topOnly > 0.0 && rowOf (voice) == 0)  pull += 1.0 / (p.topOnly + logicKilohms);
    return { through / base, through / (base + pull), diodeVolts * pull / (base + pull) };
}
constexpr double loudestVolts = fullVolts * (1.0 / 2.7) / (1.0 / 2.7 + 1.0 / converterKilohms); // a card's bottom pad

// ---- The envelope: a capacitor that empties through `hold` once the counter says so.
constexpr int never = 1 << 30;
constexpr int stepsHeld (int voice) noexcept
{
    return voice == accentHat ? 1024 : voice == openHat ? never : cardOf (voice) == toms1Card || cardOf (voice) == toms2Card ? 5120 : 64;
}
constexpr double emptyingKilohms (int card) noexcept { return card == hatCard ? 7.0 : 16.5; } // what the capacitor empties through: from how long recordings of the original last
inline double decayMicrofarads (double knob) noexcept { return 0.2 * std::pow (250.0, knob); } // the original's: 2.2 to 6.8
constexpr bool playsToItsEnd (double knob) noexcept { return knob > 0.999; }

// ---- The toms' pitches: 33k, and for the top pad 18k as well, pull down the control pin of the 555 timer that is the
// clock, 5k and 10k inside it and 3.3k on the way.
inline double timerHz (double controlVolts) noexcept
{
    constexpr double charge = 16.0e3, discharge = 1.0e3, farads = 3.3e-9;
    return 1.0 / (farads * (charge * std::log ((5.0 - 0.5 * controlVolts) / (5.0 - controlVolts)) + discharge * std::log (2.0)));
}
inline double pitchRatio (int voice) noexcept
{
    const int card = cardOf (voice);
    if ((card != toms1Card && card != toms2Card) || rowOf (voice) == 2)
        return 1.0;
    double pull = 1.0 / (33.0 + logicKilohms);
    if (rowOf (voice) == 0)
        pull += 1.0 / (18.0 + logicKilohms);
    const double path = 1.0 / (3.3 + 1.0 / pull);
    return timerHz ((1.0 + diodeVolts * path) / (1.0 / 5.0 + 1.0 / 10.0 + path)) / timerHz (10.0 / 3.0);
}

// ---- The filter: three stages of two resistors and two capacitors round an amplifier.
constexpr int filterStages = 3;
struct Stage { double hz, q; };
inline Stage filterStage (bool bright, int which) noexcept
{
    constexpr double ohms[2][filterStages][2] = { { { 6.8e3, 6.2e3 }, { 9.1e3, 9.1e3 }, { 5.1e3, 5.1e3 } }, { { 4.7e3, 4.7e3 }, { 5.6e3, 5.6e3 }, { 3.3e3, 3.3e3 } } };
    constexpr double farads[filterStages][2] = { { 0.01e-6, 0.0047e-6 }, { 0.01e-6, 560.0e-12 }, { 0.047e-6, 200.0e-12 } };
    const auto& r = ohms[bright ? 1 : 0][which];
    const auto& c = farads[which];
    const double root = std::sqrt (r[0] * r[1] * c[0] * c[1]);
    return { 1.0 / (6.283185307179586 * root), root / (c[1] * (r[0] + r[1])) };
}

// ---- The mixer: an audio fader, then an equal-power pan. The original has a fixed pair of resistors for each card; this
// law passes within half a dB of all of them (its bass is at 0, its toms at -0.91 and +0.91).
struct Sides { double left, right; };
inline Sides mixerGains (double fader, double pan) noexcept
{
    const double taper = (std::exp (3.2 * fader) - 1.0) / (std::exp (3.2) - 1.0), angle = 0.7853981633974483 * (pan + 1.0);
    return { taper * std::cos (angle), taper * std::sin (angle) };
}

constexpr float loudness (float velocity) noexcept { return velocity * velocity; } // the original's pads have one strength each; MIDI has 127
} // namespace omega::bmx::circuit
