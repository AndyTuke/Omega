#include "Audio/BmxRecordings.h"

#include <Audio/StruckSound.h>

#include <array>

namespace omega::bmx
{
namespace
{
using Bytes = std::vector<std::uint8_t>;

// Lengths are the original's: 4096 bytes a chip, four chips for a cymbal, half a chip for each percussion sound. Its toms
// last longer than one chip would, so ours have four too. Pitches, lengths and balance follow recordings of the original. The speeds
// are those each card's clock runs at with TUNE in the middle (BmxCircuit.h).
constexpr int chip = 4096;
constexpr double bassRate = 32000.0, snareRate = 29800.0, tomRate = 25700.0, cardRate = 19900.0, shakerRate = 18000.0;

// A hard beater against a slack skin: a click, then a thud that falls an octave in a hundredth of a second.
Bytes makeBass()
{
    StruckSound t (chip, bassRate, 0xd01);
    t.ring ({ 63.0, 0.080, 1.30 }, 1.7, 0.009);
    t.ring ({ 118.0, 0.022, 0.30 }, 0.6, 0.008);
    t.ring ({ 236.0, 0.010, 0.22 });
    t.noise (1200.0, 5200.0, 0.0001, 0.0030, 2.4);
    t.noise (260.0, 1200.0, 0.0003, 0.0120, 0.8);
    t.noise (900.0, 4500.0, 0.0010, 0.0120, 0.30);
    t.press (1.5);
    return t.store (0.22);
}

// Fat and low: the blow is nearly all skin, then the wires come up as it dies and carry the rest.
Bytes makeSnare()
{
    StruckSound t (chip, snareRate, 0xd02);
    t.ring ({ 176.0, 0.038, 1.0 }, 0.12, 0.012);
    t.ring ({ 262.0, 0.026, 0.30 }, 0.10, 0.012);
    t.ring ({ 402.0, 0.014, 0.25 });
    t.ring ({ 690.0, 0.009, 0.16 });
    t.noise (1200.0, 8000.0, 0.0001, 0.0040, 0.5);
    t.noise (900.0, 5200.0, 0.0090, 0.042, 0.80);
    t.noise (3500.0, 9500.0, 0.0100, 0.042, 0.75);
    t.press (1.4);
    return t.store (0.25);
}

// Thin cymbals, a few strong tones in a hiss, held at one level to the end: the card's envelope does the fading.
Bytes makeHat()
{
    StruckSound t (chip, cardRate, 0xd03);
    for (const Mode m : { Mode { 2950.0, 0.34, 0.16 }, { 4362.0, 0.34, 0.34 }, { 4436.0, 0.32, 0.30 }, { 5449.0, 0.34, 0.34 }, { 5980.0, 0.34, 0.26 },
                          { 7060.0, 0.34, 0.34 }, { 7950.0, 0.34, 0.44 }, { 8840.0, 0.34, 0.60 }, { 9080.0, 0.34, 0.60 } })
        t.ring (m);
    t.metal (50, 3000.0, 6500.0, 0.60, 0.7);
    t.metal (50, 6500.0, 9100.0, 0.80, 1.5);
    t.metal (10, 260.0, 900.0, 0.40, 0.36);
    t.noise (350.0, 2600.0, 0.0006, 0.60, 0.45);
    t.noise (3500.0, 9100.0, 0.0001, 0.004, 1.0);
    t.press (1.5);
    return t.store (0.12);
}

// A tom with both heads on: the note falls by an octave at first, and two close partials beat above it.
Bytes makeTom (double hz, double bend, double bendSeconds, double seconds, std::uint32_t seed)
{
    StruckSound t (4 * chip, tomRate, seed);
    t.ring ({ hz, seconds, 1.0 }, bend, bendSeconds);
    t.ring ({ hz * 1.72, 0.30 * seconds, 0.20 }, 0.5 * bend, bendSeconds);
    t.ring ({ hz * 2.62, 0.16 * seconds, 0.12 }, 0.08, 0.016);
    t.ring ({ hz * 3.55, 0.10 * seconds, 0.08 });
    t.noise (900.0, 5200.0, 0.0001, 0.0055, 1.6);
    t.noise (180.0, 1400.0, 0.001, 0.050, 0.34);
    t.noise (1000.0, 6000.0, 0.001, 0.020, 0.45); // the room and the skin's rattle, a little longer than the stick
    t.press (1.3);
    return t.store (0.30);
}

// The tip of the stick on a heavy cymbal: a ping over a steady wash.
Bytes makeRide()
{
    StruckSound t (4 * chip, cardRate, 0xd05);
    for (const Mode m : { Mode { 630.0, 0.30, 0.05 }, { 842.0, 0.30, 0.06 }, { 1262.0, 0.26, 0.06 }, { 3480.0, 0.22, 0.20 }, { 3910.0, 0.22, 0.22 },
                          { 4591.0, 0.24, 0.32 }, { 5120.0, 0.20, 0.26 }, { 5930.0, 0.20, 0.48 }, { 7010.0, 0.20, 0.34 } })
        t.ring (m);
    t.metal (90, 2700.0, 8300.0, 0.30, 0.80);
    t.metal (30, 3000.0, 9000.0, 0.020, 0.8);
    t.noise (4000.0, 9000.0, 0.0001, 0.0050, 1.0);
    t.noise (4500.0, 8000.0, 0.010, 0.22, 0.8);
    t.press (1.3);
    return t.store (0.45);
}

// A cymbal hit on its edge: the middle of it swells after the blow, then all of it fades.
Bytes makeCrash()
{
    StruckSound t (4 * chip, cardRate, 0xd06);
    t.metal (90, 2700.0, 5000.0, 0.90, 0.7);
    t.metal (90, 5000.0, 8500.0, 1.00, 1.0);
    t.metal (24, 420.0, 2500.0, 0.50, 0.22);
    for (const Mode m : { Mode { 3030.0, 0.60, 0.16 }, { 4575.0, 0.60, 0.20 }, { 5979.0, 0.60, 0.24 }, { 7185.0, 0.55, 0.24 } })
        t.ring (m);
    t.noise (4500.0, 8000.0, 0.030, 0.60, 1.0);
    t.noise (3000.0, 9000.0, 0.0001, 0.012, 1.1);
    t.press (1.4);
    return t.store (0.35);
}

// Small discs: they clash at the blow and once more as they fall back.
Bytes makeTambourine()
{
    StruckSound t (chip / 2, cardRate, 0xd07);
    for (const Mode m : { Mode { 3998.0, 0.045, 0.28 }, { 4330.0, 0.045, 0.52 }, { 4954.0, 0.045, 0.44 }, { 5153.0, 0.040, 0.28 }, { 8700.0, 0.050, 0.60 }, { 9050.0, 0.050, 0.60 } })
        t.ring (m);
    t.metal (34, 3300.0, 9100.0, 0.060, 1.0);
    t.metal (20, 7000.0, 9100.0, 0.060, 0.8, 0.014);
    t.press (1.4);
    return t.store (0.25);
}

// Rim and skin together: a hard, ringing crack.
Bytes makeRimshot()
{
    StruckSound t (chip / 2, cardRate, 0xd08);
    for (const Mode m : { Mode { 1069.0, 0.0140, 1.0 }, { 872.0, 0.0120, 0.50 }, { 1112.0, 0.0120, 0.40 }, { 2320.0, 0.0090, 0.28 }, { 2870.0, 0.0090, 0.36 },
                          { 3210.0, 0.0085, 0.36 }, { 4660.0, 0.0050, 0.20 }, { 140.0, 0.025, 0.12 } })
        t.ring (m);
    t.noise (1500.0, 9000.0, 0.0001, 0.0016, 1.0);
    t.noise (300.0, 9000.0, 0.002, 0.035, 0.55);
    t.press (1.6);
    return t.store (0.3);
}

// Seeds thrown against the end of a gourd: they need a moment to arrive.
Bytes makeShaker()
{
    StruckSound t (chip / 2, shakerRate, 0xd09);
    t.noise (7500.0, 8200.0, 0.030, 0.090, 1.0);
    t.noise (3500.0, 8200.0, 0.030, 0.070, 0.12);
    return t.store (0.12);
}

// Several people, not quite together, close to the microphone.
Bytes makeClaps()
{
    StruckSound t (chip / 2, shakerRate, 0xd0a);
    for (const auto& [when, level] : std::array<std::array<double, 2>, 4> {{ { 0.0, 0.8 }, { 0.0110, 0.75 }, { 0.0225, 0.9 }, { 0.0340, 1.0 } }})
    {
        t.noise (850.0, 2100.0, 0.0002, 0.0055, 2.3 * level, when);
        t.noise (2200.0, 4200.0, 0.0001, 0.0040, 0.35 * level, when);
    }
    t.noise (850.0, 2100.0, 0.002, 0.045, 1.9, 0.0340);
    t.press (1.6);
    return t.store (0.2);
}
} // namespace

std::span<const std::uint8_t> recording (Recording which)
{
    static const std::array<Bytes, numRecordings> chips {
        makeBass(), makeSnare(), makeHat(), makeTom (134.0, 0.72, 0.036, 0.290, 0xd04), makeTom (86.0, 0.80, 0.040, 0.330, 0xd14), makeRide(), makeCrash(),
        makeTambourine(), makeRimshot(), makeShaker(), makeClaps()
    };
    return chips[(size_t) which];
}
} // namespace omega::bmx
