#include "Audio/BmxRecordings.h"

#include <Audio/StruckSound.h>

#include <array>

namespace omega::bmx
{
namespace
{
using Bytes = std::vector<std::uint8_t>;

// Lengths are the original's: 4096 bytes a chip, four chips for a cymbal, half a chip for each percussion sound. The speeds
// are those each card's clock runs at with TUNE in the middle (BmxCircuit.h).
constexpr int chip = 4096;
constexpr double bassRate = 32000.0, snareRate = 29800.0, cardRate = 25700.0, shakerRate = 24000.0;

// A hard beater against a slack skin: a click, then a thud that falls two octaves in a tenth of a second.
Bytes makeBass()
{
    StruckSound t (chip, bassRate, 0xd01);
    t.ring ({ 38.0, 0.110, 1.30 }, 4.6, 0.012);
    t.ring ({ 60.0, 0.055, 0.70 }, 1.6, 0.012);
    t.ring ({ 118.0, 0.016, 0.45 }, 0.6, 0.008);
    t.ring ({ 236.0, 0.009, 0.35 });
    t.noise (1200.0, 5200.0, 0.0001, 0.0030, 5.0);
    t.noise (260.0, 1200.0, 0.0003, 0.0080, 1.6);
    t.press (2.4);
    return t.store (0.22);
}

// Fat and low: the blow is nearly all skin, then the wires come up as it dies and carry the rest.
Bytes makeSnare()
{
    StruckSound t (chip, snareRate, 0xd02);
    t.ring ({ 146.0, 0.026, 1.0 }, 0.30, 0.016);
    t.ring ({ 243.0, 0.021, 0.62 }, 0.10, 0.012);
    t.ring ({ 402.0, 0.012, 0.25 });
    t.ring ({ 690.0, 0.009, 0.22 });
    t.noise (1200.0, 8000.0, 0.0001, 0.0040, 0.5);
    t.noise (900.0, 5200.0, 0.0220, 0.040, 2.3);
    t.noise (3500.0, 9500.0, 0.0260, 0.040, 1.4);
    t.press (2.1);
    return t.store (0.25);
}

// Thin cymbals, a few strong tones in a hiss, held at one level to the end: the card's envelope does the fading.
Bytes makeHat()
{
    StruckSound t (chip, cardRate, 0xd03);
    for (const Mode m : { Mode { 2950.0, 0.30, 0.22 }, { 4430.0, 0.32, 0.34 }, { 5380.0, 0.30, 0.36 }, { 5980.0, 0.30, 0.30 }, { 7060.0, 0.28, 0.42 },
                          { 8840.0, 0.26, 0.40 }, { 9430.0, 0.26, 0.34 }, { 9860.0, 0.24, 0.30 }, { 11050.0, 0.22, 0.26 } })
        t.ring (m);
    t.metal (70, 3000.0, 11600.0, 0.40, 1.0);
    t.noise (6200.0, 11800.0, 0.0006, 0.45, 1.5);
    t.noise (350.0, 2600.0, 0.0006, 0.45, 0.35);
    t.noise (3500.0, 11000.0, 0.0001, 0.004, 1.3);
    t.press (1.5);
    return t.store (0.12);
}

// A tom with both heads on: the note falls by an octave at first, and two close partials beat above it.
Bytes makeTom (double hz, double bend, double bendSeconds, double seconds, std::uint32_t seed)
{
    StruckSound t (chip, cardRate, seed);
    t.ring ({ hz, seconds, 1.0 }, bend, bendSeconds);
    t.ring ({ hz * 1.93, 0.45 * seconds, 0.40 }, 0.18, 0.018);
    t.ring ({ hz * 2.62, 0.32 * seconds, 0.26 }, 0.08, 0.016);
    t.ring ({ hz * 3.55, 0.20 * seconds, 0.15 });
    t.ring ({ hz * 5.20, 0.12 * seconds, 0.10 });
    t.noise (900.0, 5200.0, 0.0001, 0.0055, 5.0);
    t.noise (60.0, 260.0, 0.0002, 0.0060, 2.5);
    t.noise (180.0, 1400.0, 0.001, 0.034, 1.1);
    t.press (2.0);
    return t.store (0.18);
}

// The tip of the stick on a heavy cymbal: a ping over a low, steady hum.
Bytes makeRide()
{
    StruckSound t (4 * chip, cardRate, 0xd05);
    for (const Mode m : { Mode { 575.0, 0.42, 0.13 }, { 630.0, 0.45, 0.13 }, { 842.0, 0.44, 0.16 }, { 1262.0, 0.40, 0.16 }, { 2215.0, 0.28, 0.14 },
                          { 3480.0, 0.24, 0.12 }, { 5120.0, 0.24, 0.20 }, { 7010.0, 0.30, 0.42 }, { 8040.0, 0.28, 0.42 }, { 9480.0, 0.26, 0.42 },
                          { 11300.0, 0.24, 0.36 } })
        t.ring (m);
    t.metal (70, 4200.0, 11700.0, 0.36, 0.60);
    t.metal (30, 3000.0, 11500.0, 0.020, 1.1);
    t.noise (4000.0, 11500.0, 0.0001, 0.0050, 1.6);
    t.noise (6500.0, 11800.0, 0.010, 0.30, 0.8);
    t.press (1.3);
    return t.store (0.45);
}

// A cymbal hit on its edge: the middle of it swells after the blow, then all of it fades.
Bytes makeCrash()
{
    StruckSound t (4 * chip, cardRate, 0xd06);
    t.metal (130, 2600.0, 11600.0, 0.46, 1.0);
    t.metal (24, 420.0, 1500.0, 0.30, 0.32);
    for (const Mode m : { Mode { 3030.0, 0.40, 0.16 }, { 3900.0, 0.38, 0.18 }, { 5125.0, 0.34, 0.18 }, { 6080.0, 0.30, 0.16 } })
        t.ring (m);
    t.noise (3000.0, 9000.0, 0.030, 0.34, 1.7);
    t.noise (3000.0, 11500.0, 0.0001, 0.012, 1.1);
    t.press (1.4);
    return t.store (0.5);
}

// Small discs: they clash at the blow and once more as they fall back.
Bytes makeTambourine()
{
    StruckSound t (chip / 2, cardRate, 0xd07);
    for (const Mode m : { Mode { 4520.0, 0.030, 0.34 }, { 5710.0, 0.034, 0.40 }, { 5930.0, 0.034, 0.38 }, { 9810.0, 0.026, 0.40 }, { 10330.0, 0.024, 0.34 } })
        t.ring (m);
    t.metal (34, 4300.0, 11600.0, 0.032, 1.0);
    t.metal (20, 4800.0, 11500.0, 0.026, 0.55, 0.014);
    t.noise (8200.0, 11800.0, 0.0003, 0.026, 1.8);
    t.press (1.4);
    return t.store (0.25);
}

// Rim and skin together: a hard, ringing crack.
Bytes makeRimshot()
{
    StruckSound t (chip / 2, cardRate, 0xd08);
    for (const Mode m : { Mode { 1030.0, 0.0125, 1.0 }, { 872.0, 0.011, 0.50 }, { 1112.0, 0.010, 0.45 }, { 2320.0, 0.0070, 0.42 }, { 2870.0, 0.0060, 0.32 },
                          { 3210.0, 0.0055, 0.30 }, { 4660.0, 0.0040, 0.24 }, { 262.0, 0.017, 0.24 } })
        t.ring (m);
    t.noise (1500.0, 9000.0, 0.0001, 0.0016, 1.8);
    t.noise (2500.0, 8000.0, 0.002, 0.022, 0.30);
    t.press (1.6);
    return t.store (0.3);
}

// Seeds thrown against the end of a gourd: they need a moment to arrive.
Bytes makeShaker()
{
    StruckSound t (chip / 2, shakerRate, 0xd09);
    t.noise (9800.0, 11000.0, 0.020, 0.040, 1.0);
    t.noise (5000.0, 10500.0, 0.020, 0.030, 0.15);
    return t.store (0.18);
}

// Several people, not quite together, close to the microphone.
Bytes makeClaps()
{
    StruckSound t (chip / 2, shakerRate, 0xd0a);
    for (const auto& [when, level] : std::array<std::array<double, 2>, 4> {{ { 0.0, 0.8 }, { 0.0085, 0.75 }, { 0.0175, 0.9 }, { 0.0265, 1.0 } }})
    {
        t.noise (1000.0, 2500.0, 0.0002, 0.0042, 2.3 * level, when);
        t.noise (2200.0, 4200.0, 0.0001, 0.0030, 0.8 * level, when);
    }
    t.noise (1000.0, 2800.0, 0.002, 0.020, 1.3, 0.0265);
    t.press (1.6);
    return t.store (0.3);
}
} // namespace

std::span<const std::uint8_t> recording (Recording which)
{
    static const std::array<Bytes, numRecordings> chips {
        makeBass(), makeSnare(), makeHat(), makeTom (122.0, 1.15, 0.018, 0.075, 0xd04), makeTom (76.0, 1.45, 0.011, 0.105, 0xd14), makeRide(), makeCrash(),
        makeTambourine(), makeRimshot(), makeShaker(), makeClaps()
    };
    return chips[(size_t) which];
}
} // namespace omega::bmx
