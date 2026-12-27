#include "Audio/LmDrumRecordings.h"

#include <Audio/StruckSound.h>

#include <array>
#include <cmath>
#include <vector>

namespace omega::lmdrum
{
namespace
{
// Lengths are the original's: 4096 bytes a chip, two chips for a tom, four for the hi-hat, eight for a cymbal. The speeds are
// those the knobs' starting positions give. Pitches, lengths and balance follow recordings of the original.
constexpr int chip = 4096;
constexpr double shared = 26500.0, snareRate = 28700.0, tomRate = 27000.0, congaRate = 27700.0;

// A dry, tight studio kick: the skin falling to its note, the shell above it, and the felt beater.
std::vector<std::uint8_t> makeBass()
{
    StruckSound t (chip, shared, 0x1b45);
    t.ring ({ 63.0, 0.045, 1.0 }, 1.5, 0.012);
    t.ring ({ 112.0, 0.020, 0.30 }, 0.5, 0.010);
    t.ring ({ 187.0, 0.014, 0.18 });
    t.ring ({ 410.0, 0.007, 0.12 });
    t.noise (900.0, 4200.0, 0.0002, 0.0035, 1.6);
    t.noise (150.0, 900.0, 0.0008, 0.018, 0.40);
    t.noise (900.0, 4500.0, 0.0010, 0.014, 0.25);
    t.press (1.3);
    return t.store (0.25);
}

// The crack of the stick, two heads close in pitch, and the wires, which answer a moment later and last longest.
std::vector<std::uint8_t> makeSnare()
{
    StruckSound t (chip, snareRate, 0x53a2);
    t.ring ({ 155.0, 0.040, 1.0 }, 0.06, 0.012);
    t.ring ({ 236.0, 0.032, 0.66 }, 0.12, 0.010);
    t.ring ({ 331.0, 0.018, 0.24 });
    t.ring ({ 478.0, 0.013, 0.16 });
    t.ring ({ 912.0, 0.010, 0.10 });
    t.noise (1400.0, 9000.0, 0.0001, 0.0045, 1.4);
    t.noise (2200.0, 12000.0, 0.0025, 0.050, 0.95);
    t.noise (500.0, 2200.0, 0.0015, 0.030, 0.35);
    t.press (1.5);
    return t.store (0.22);
}

// The stick laid across the rim: hard wood, over almost at once.
std::vector<std::uint8_t> makeSidestick()
{
    StruckSound t (chip, snareRate, 0x7001);
    t.ring ({ 495.0, 0.018, 0.28 });
    t.ring ({ 734.0, 0.019, 0.60 });
    t.ring ({ 1239.0, 0.017, 0.62 });
    t.ring ({ 1720.0, 0.013, 0.60 });
    t.ring ({ 2480.0, 0.0110, 0.40 });
    t.ring ({ 3630.0, 0.0090, 0.40 });
    t.ring ({ 210.0, 0.024, 0.20 });
    t.noise (1500.0, 9000.0, 0.0001, 0.0018, 1.2);
    t.noise (300.0, 3000.0, 0.001, 0.030, 0.20);
    t.noise (6000.0, 13000.0, 0.0005, 0.024, 0.60);
    return t.store (0.3);
}

// Two cymbals left open against each other. The closed hi-hat is the same recording, cut short by the hi-hat's amplifier.
std::vector<std::uint8_t> makeHat()
{
    StruckSound t (4 * chip, shared, 0x4a7);
    t.metal (60, 2900.0, 7000.0, 0.45, 0.80);
    t.metal (70, 7000.0, 12100.0, 0.60, 1.25);
    t.metal (14, 850.0, 2900.0, 0.40, 0.40);
    t.ring ({ 379.0, 0.40, 0.09 });
    t.ring ({ 480.0, 0.40, 0.12 });
    t.noise (7500.0, 12100.0, 0.0008, 0.40, 0.95);
    t.noise (3500.0, 12000.0, 0.0001, 0.006, 1.2);
    t.press (1.4);
    return t.store (0.18);
}

// A dead, close-miked tom. The numbers are a round skin's own series, pulled down by the air under it.
std::vector<std::uint8_t> makeTom()
{
    StruckSound t (2 * chip, tomRate, 0x70a);
    const double hz = 152.0;
    t.ring ({ hz, 0.120, 1.0 }, 0.52, 0.070);
    t.ring ({ hz * 1.50, 0.040, 0.10 }, 0.30, 0.050);
    t.ring ({ hz * 2.44, 0.030, 0.08 });
    t.ring ({ hz * 4.70, 0.011, 0.07 });
    t.noise (1000.0, 6000.0, 0.0001, 0.0045, 1.4);
    t.noise (200.0, 1400.0, 0.001, 0.055, 0.24);
    t.noise (900.0, 8000.0, 0.001, 0.045, 0.34); // the room and the skin's rattle, a good deal longer than the stick
    t.press (1.3);
    return t.store (0.2);
}

// An open tone: the fingers' slap, then a clear note with little above it.
std::vector<std::uint8_t> makeConga()
{
    StruckSound t (2 * chip, congaRate, 0xc06);
    const double hz = 230.0;
    t.ring ({ hz, 0.068, 1.0 }, 0.02, 0.012);
    t.ring ({ hz * 1.42, 0.040, 0.36 });
    t.ring ({ hz * 2.52, 0.024, 0.26 });
    t.ring ({ hz * 3.71, 0.014, 0.18 });
    t.noise (1100.0, 6500.0, 0.0001, 0.0040, 1.0);
    t.noise (350.0, 1500.0, 0.0006, 0.012, 0.35);
    return t.store (0.2);
}

// The stick's ping on a heavy cymbal, over a low wash that is slower to speak.
std::vector<std::uint8_t> makeRide()
{
    StruckSound t (8 * chip, shared, 0x21de);
    for (const Mode m : { Mode { 444.0, 0.70, 0.17 }, { 519.0, 0.75, 0.20 }, { 662.0, 0.70, 0.10 }, { 810.0, 0.65, 0.12 }, { 949.0, 0.70, 0.20 }, { 1510.0, 0.60, 0.14 },
                          { 2080.0, 0.55, 0.12 }, { 2919.0, 0.60, 0.26 }, { 4115.0, 0.50, 0.22 }, { 5380.0, 0.45, 0.16 } })
        t.ring (m);
    t.metal (60, 1700.0, 7000.0, 0.75, 0.45);
    t.metal (60, 7000.0, 12100.0, 0.95, 0.95);
    t.metal (30, 2600.0, 12000.0, 0.035, 0.7);
    t.noise (4000.0, 12000.0, 0.0001, 0.0045, 0.8);
    t.press (1.4);
    return t.store (0.35);
}

// A thin cymbal hit hard on its edge: everything at once, the low part blooming after the blow.
std::vector<std::uint8_t> makeCrash()
{
    StruckSound t (8 * chip, shared, 0xc4a5);
    for (const Mode m : { Mode { 497.0, 0.60, 0.13 }, { 662.0, 0.60, 0.15 }, { 857.0, 0.50, 0.11 } })
        t.ring (m);
    t.metal (30, 420.0, 2500.0, 0.60, 0.22);
    t.metal (130, 2500.0, 12000.0, 0.95, 1.0);
    t.noise (2400.0, 6500.0, 0.0030, 0.55, 1.10);
    t.noise (700.0, 4000.0, 0.016, 0.42, 0.15);
    t.noise (3000.0, 12000.0, 0.0001, 0.010, 1.0);
    t.press (1.3);
    return t.store (0.35);
}

// Steel beads dragged round a cylinder: many small ticks, thickest in the middle of the stroke.
std::vector<std::uint8_t> makeCabasa()
{
    StruckSound t (chip, shared, 0xcaba);
    t.noise (3400.0, 12100.0, 0.008, 0.020, 1.0);
    WhiteNoise where (0xbead);
    for (int i = 0; i < 85; ++i)
    {
        const double at = 0.002 + 0.050 * std::pow (0.5 + 0.5 * where.next(), 1.25);
        const double swell = std::sin (3.141592653589793 * std::min (1.0, at / 0.053));
        t.ring ({ 7600.0 + 4300.0 * where.next(), 0.0016, 0.55 * swell * (0.6 + 0.4 * where.next()) }, 0.0, 0.02, at);
    }
    return t.store (0.2);
}

// Pairs of small discs: they clash at the blow and again as they fall back.
std::vector<std::uint8_t> makeTambourine()
{
    StruckSound t (chip, shared, 0x7a3b);
    t.ring ({ 6324.0, 0.045, 0.30 });
    t.ring ({ 7050.0, 0.045, 0.18 });
    t.metal (34, 4600.0, 12000.0, 0.060, 1.0);
    t.metal (22, 5200.0, 9000.0, 0.042, 0.55, 0.015);
    t.metal (18, 5600.0, 9000.0, 0.036, 0.40, 0.033);
    t.noise (6000.0, 12000.0, 0.0003, 0.034, 0.40);
    t.noise (3000.0, 9000.0, 0.0001, 0.0025, 0.60);
    t.press (1.4);
    return t.store (0.25);
}

// A small cowbell, damped: one strong note and a clank above it.
std::vector<std::uint8_t> makeCowbell()
{
    StruckSound t (chip, shared, 0xc0b);
    for (const Mode m : { Mode { 511.0, 0.025, 1.0 }, { 768.0, 0.018, 0.16 }, { 1390.0, 0.014, 0.12 }, { 2015.0, 0.012, 0.10 }, { 2860.0, 0.010, 0.10 },
                          { 3710.0, 0.008, 0.08 } })
        t.ring (m);
    t.noise (1800.0, 9000.0, 0.0001, 0.0022, 0.6);
    return t.store (0.3);
}

// Several people, never quite together, in a small room.
std::vector<std::uint8_t> makeClaps()
{
    StruckSound t (chip, shared, 0xc1a9);
    const std::array<std::array<double, 2>, 5> hands {{ { 0.0, 0.75 }, { 0.0065, 0.60 }, { 0.0125, 0.85 }, { 0.0190, 0.70 }, { 0.0245, 1.0 } }};
    for (const auto& [when, level] : hands)
    {
        t.noise (750.0, 2000.0, 0.0002, 0.0045, 2.2 * level, when);
        t.noise (1800.0, 5000.0, 0.0001, 0.0028, 0.5 * level, when);
    }
    t.noise (700.0, 2200.0, 0.002, 0.036, 1.1, 0.0245);
    t.press (1.4);
    return t.store (0.3);
}
} // namespace

std::span<const std::uint8_t> recording (Recording which)
{
    static const std::array<std::vector<std::uint8_t>, numRecordings> chips {
        makeBass(), makeSnare(), makeSidestick(), makeHat(), makeTom(), makeConga(),
        makeRide(), makeCrash(), makeCabasa(), makeTambourine(), makeCowbell(), makeClaps()
    };
    return chips[(size_t) which];
}
} // namespace omega::lmdrum
