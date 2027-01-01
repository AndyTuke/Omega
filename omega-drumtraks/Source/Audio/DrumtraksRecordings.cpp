#include "Audio/DrumtraksRecordings.h"
#include "Audio/DrumtraksCircuit.h"

#include <Audio/StruckSound.h>

#include <array>
#include <cmath>
#include <vector>

namespace omega::drumtraks
{
namespace
{
constexpr int chip = 4096; // bytes
// Each is made at the speed its drum has in the middle of its tuning.
double middle (Drum d) { return circuit::drumClockHz (d, 8.0); }

// A big studio kick, close and dry: a slap, then a round thump that falls to its note.
std::vector<std::uint8_t> makeBass()
{
    StruckSound t (chip, middle (bass), 0x4001);
    t.ring ({ 62.0, 0.052, 1.0 }, 1.1, 0.014);
    t.ring ({ 98.0, 0.030, 0.35 }, 0.6, 0.012);
    t.ring ({ 173.0, 0.014, 0.22 });
    t.noise (1400.0, 7000.0, 0.0001, 0.0030, 2.0);
    t.noise (200.0, 1200.0, 0.0006, 0.014, 0.45);
    t.press (1.6);
    return t.store (0.2);
}

// Deep and wet: a slack head with a lot of wire under it and a short room round it.
std::vector<std::uint8_t> makeSnare()
{
    StruckSound t (chip, middle (snare), 0x4002);
    t.ring ({ 178.0, 0.046, 1.0 }, 0.10, 0.012);
    t.ring ({ 284.0, 0.030, 0.55 }, 0.10, 0.010);
    t.ring ({ 420.0, 0.016, 0.24 });
    t.ring ({ 655.0, 0.012, 0.14 });
    t.noise (1200.0, 8000.0, 0.0001, 0.0050, 1.7);
    t.noise (1700.0, 11000.0, 0.0020, 0.048, 2.0);
    t.noise (450.0, 2000.0, 0.0020, 0.034, 0.70);
    t.press (1.9);
    return t.store (0.2);
}

std::vector<std::uint8_t> makeRim()
{
    StruckSound t (chip, middle (rim), 0x4003);
    t.ring ({ 445.0, 0.020, 0.55 });
    t.ring ({ 812.0, 0.017, 0.65 });
    t.ring ({ 1680.0, 0.013, 0.90 });
    t.ring ({ 2310.0, 0.010, 0.45 });
    t.ring ({ 3850.0, 0.007, 0.35 });
    t.noise (1800.0, 9000.0, 0.0001, 0.0016, 1.5);
    t.noise (900.0, 7000.0, 0.0008, 0.020, 0.22);
    return t.store (0.3);
}

// A big tom left to ring. Both keys play it, each with a tuning of its own.
std::vector<std::uint8_t> makeTom()
{
    StruckSound t (2 * chip, middle (tom1), 0x4004);
    const double hz = 132.0;
    t.ring ({ hz, 0.160, 1.0 }, 0.38, 0.060);
    t.ring ({ hz * 1.59, 0.070, 0.24 }, 0.25, 0.050);
    t.ring ({ hz * 2.14, 0.050, 0.14 }, 0.15, 0.040);
    t.ring ({ hz * 3.16, 0.022, 0.10 });
    t.noise (1000.0, 6000.0, 0.0001, 0.0040, 1.7);
    t.noise (180.0, 1300.0, 0.001, 0.060, 0.28);
    t.press (1.4);
    return t.store (0.25);
}

// A full, loud cymbal: everything at once, a low roar that blooms after the blow, a long bright tail.
std::vector<std::uint8_t> makeCrash()
{
    StruckSound t (8 * chip, middle (crash), 0x4005);
    for (const Mode m : { Mode { 391.0, 0.45, 0.14 }, { 583.0, 0.50, 0.15 }, { 742.0, 0.45, 0.12 }, { 1013.0, 0.40, 0.10 } })
        t.ring (m);
    t.metal (40, 480.0, 2600.0, 0.50, 0.32);
    t.metal (140, 2600.0, 11000.0, 0.65, 1.0);
    t.noise (2600.0, 9000.0, 0.0030, 0.42, 1.20);
    t.noise (600.0, 3600.0, 0.014, 0.34, 0.25);
    t.noise (3000.0, 12000.0, 0.0001, 0.010, 1.2);
    t.press (1.7);
    return t.store (0.4);
}

std::vector<std::uint8_t> makeRide()
{
    StruckSound t (8 * chip, middle (ride), 0x4006);
    for (const Mode m : { Mode { 402.0, 0.50, 0.14 }, { 617.0, 0.60, 0.20 }, { 905.0, 0.50, 0.16 }, { 1370.0, 0.50, 0.18 }, { 2240.0, 0.45, 0.20 },
                          { 3180.0, 0.50, 0.34 }, { 4420.0, 0.40, 0.28 }, { 5730.0, 0.35, 0.18 } })
        t.ring (m);
    t.metal (70, 1500.0, 6500.0, 0.55, 0.50);
    t.metal (60, 6500.0, 11000.0, 0.70, 0.80);
    t.metal (30, 2800.0, 11000.0, 0.030, 0.9);
    t.noise (4000.0, 12000.0, 0.0001, 0.0040, 1.0);
    t.press (1.5);
    return t.store (0.4);
}

// Two cymbals just touching. The closed hi-hat is the same bytes, let down early.
std::vector<std::uint8_t> makeHat()
{
    StruckSound t (2 * chip, middle (closedHat), 0x4007);
    t.metal (60, 3200.0, 7600.0, 0.16, 0.75);
    t.metal (80, 7600.0, 14000.0, 0.20, 1.30);
    t.metal (14, 900.0, 3200.0, 0.14, 0.35);
    t.ring ({ 9300.0, 0.16, 0.22 });
    t.noise (7000.0, 14000.0, 0.0006, 0.16, 1.0);
    t.noise (3500.0, 13000.0, 0.0001, 0.005, 1.3);
    t.press (1.4);
    return t.store (0.06);
}

std::vector<std::uint8_t> makeClaps()
{
    StruckSound t (chip, middle (claps), 0x4008);
    const std::array<std::array<double, 2>, 4> hands {{ { 0.0, 0.80 }, { 0.0095, 0.70 }, { 0.0190, 0.90 }, { 0.0290, 1.0 } }};
    for (const auto& [when, level] : hands)
    {
        t.noise (800.0, 1900.0, 0.0002, 0.0050, 2.4 * level, when);
        t.noise (1700.0, 5200.0, 0.0001, 0.0030, 0.8 * level, when);
    }
    t.noise (700.0, 2400.0, 0.002, 0.045, 1.2, 0.0290);
    t.press (1.6);
    return t.store (0.3);
}

std::vector<std::uint8_t> makeTambourine()
{
    StruckSound t (chip, middle (tambourine), 0x4009);
    t.metal (34, 4200.0, 8600.0, 0.060, 1.0);
    t.metal (22, 4600.0, 8200.0, 0.046, 0.60, 0.018);
    t.metal (18, 4800.0, 8200.0, 0.040, 0.45, 0.040);
    t.ring ({ 5240.0, 0.050, 0.30 });
    t.noise (4500.0, 8800.0, 0.0003, 0.040, 0.50);
    t.noise (2000.0, 8000.0, 0.0001, 0.0025, 0.70);
    t.press (1.5);
    return t.store (0.25);
}

// Its two notes ring against each other: a real bell, hollow and hard.
std::vector<std::uint8_t> makeCowbell()
{
    StruckSound t (chip, middle (cowbell), 0x400a);
    for (const Mode m : { Mode { 562.0, 0.020, 1.0 }, { 845.0, 0.017, 0.80 }, { 1620.0, 0.014, 0.30 }, { 2390.0, 0.012, 0.24 }, { 3460.0, 0.010, 0.20 },
                          { 4700.0, 0.009, 0.14 } })
        t.ring (m);
    t.noise (1800.0, 8000.0, 0.0001, 0.0022, 0.9);
    t.press (1.3);
    return t.store (0.3);
}

// Steel beads dragged round a cylinder: many small ticks, thickest in the middle of the stroke.
std::vector<std::uint8_t> makeCabasa()
{
    StruckSound t (chip, middle (cabasa), 0x400b);
    t.noise (3600.0, 12000.0, 0.010, 0.022, 1.0);
    WhiteNoise where (0xbead5);
    for (int i = 0; i < 90; ++i)
    {
        const double at = 0.002 + 0.060 * std::pow (0.5 + 0.5 * where.next(), 1.2);
        const double swell = std::sin (3.141592653589793 * std::min (1.0, at / 0.063));
        t.ring ({ 7200.0 + 4000.0 * where.next(), 0.0016, 0.60 * swell * (0.6 + 0.4 * where.next()) }, 0.0, 0.02, at);
    }
    return t.store (0.2);
}
} // namespace

std::span<const std::uint8_t> recording (Recording which)
{
    static const std::array<std::vector<std::uint8_t>, numRecordings> chips {
        makeBass(), makeSnare(), makeRim(), makeTom(), makeCrash(), makeRide(), makeHat(), makeClaps(), makeTambourine(), makeCowbell(), makeCabasa() };
    return chips[(size_t) which];
}
} // namespace omega::drumtraks
