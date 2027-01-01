#include "Audio/Sp12Recordings.h"
#include "Audio/Sp12Circuit.h"
#include "Sequencer/Sp12Kit.h"

#include <Audio/StruckSound.h>

#include <array>
#include <cmath>
#include <vector>

namespace omega::sp12
{
namespace
{
using Values = std::vector<std::int16_t>;
constexpr double rate = circuit::machineRate;
StruckSound room (double seconds, std::uint32_t seed) { return StruckSound ((int) (seconds * rate), rate, seed); }

// ---- The kit

// A studio kick with a hole in the front and a pillow inside: the beater first, then a short deep push.
Values makeBass1()
{
    auto t = room (0.34, 0x1201);
    t.ring ({ 54.0, 0.070, 1.0 }, 1.30, 0.011);
    t.ring ({ 91.0, 0.034, 0.34 }, 0.70, 0.010);
    t.ring ({ 210.0, 0.012, 0.20 });
    t.noise (1800.0, 9000.0, 0.0001, 0.0028, 2.6);
    t.noise (250.0, 1100.0, 0.0004, 0.016, 0.55);
    t.press (1.7);
    return t.store16 (0.25);
}

// A bigger one left open: it booms.
Values makeBass2()
{
    auto t = room (0.50, 0x1202);
    t.ring ({ 47.0, 0.135, 1.0 }, 0.75, 0.022);
    t.ring ({ 74.0, 0.085, 0.45 }, 0.50, 0.018);
    t.ring ({ 128.0, 0.040, 0.18 }, 0.30, 0.015);
    t.noise (900.0, 4500.0, 0.0002, 0.0045, 1.5);
    t.noise (120.0, 700.0, 0.0010, 0.040, 0.45);
    t.press (1.4);
    return t.store16 (0.30);
}

// Bright and tight, with a hard edge.
Values makeSnare1()
{
    auto t = room (0.36, 0x1203);
    t.ring ({ 204.0, 0.040, 1.0 }, 0.09, 0.010);
    t.ring ({ 331.0, 0.030, 0.62 }, 0.08, 0.009);
    t.ring ({ 486.0, 0.018, 0.30 });
    t.ring ({ 742.0, 0.014, 0.18 });
    t.noise (1500.0, 12000.0, 0.0001, 0.0055, 2.1);
    t.noise (2200.0, 12000.0, 0.0015, 0.062, 1.9);
    t.noise (500.0, 2200.0, 0.0015, 0.035, 0.55);
    t.press (1.8);
    return t.store16 (0.25);
}

// Deep, slack and roomy.
Values makeSnare2()
{
    auto t = room (0.50, 0x1204);
    t.ring ({ 158.0, 0.066, 1.0 }, 0.12, 0.014);
    t.ring ({ 252.0, 0.046, 0.55 }, 0.10, 0.012);
    t.ring ({ 372.0, 0.024, 0.26 });
    t.noise (900.0, 8000.0, 0.0002, 0.0060, 1.6);
    t.noise (1300.0, 9500.0, 0.0030, 0.085, 1.5);
    t.noise (300.0, 1700.0, 0.0060, 0.110, 0.55);
    t.press (1.9);
    return t.store16 (0.30);
}

// The electronic kind of the time: a falling tone under a burst of noise.
Values electronicSnare (double hz, double seconds, double hiss, std::uint32_t seed)
{
    auto t = room (4.6 * seconds, seed);
    t.ring ({ hz, 0.55 * seconds, 1.0 }, 1.4, 0.022);
    t.ring ({ hz * 1.5, 0.40 * seconds, 0.35 }, 1.4, 0.022);
    t.noise (700.0, 11000.0, 0.0002, seconds, 2.6 * hiss);
    t.noise (2500.0, 12000.0, 0.0001, 0.006, 1.6);
    t.press (1.6);
    return t.store16 (0.25);
}

Values makeRim()
{
    auto t = room (0.16, 0x1207);
    t.ring ({ 486.0, 0.022, 0.50 });
    t.ring ({ 905.0, 0.019, 0.75 });
    t.ring ({ 1735.0, 0.014, 0.95 });
    t.ring ({ 2590.0, 0.010, 0.42 });
    t.ring ({ 4120.0, 0.007, 0.32 });
    t.noise (2000.0, 11000.0, 0.0001, 0.0014, 1.6);
    t.noise (1000.0, 8000.0, 0.0008, 0.018, 0.18);
    return t.store16 (0.3);
}

Values makeCowbell()
{
    auto t = room (0.34, 0x1208);
    for (const Mode m : { Mode { 587.0, 0.052, 1.0 }, { 871.0, 0.045, 0.85 }, { 1695.0, 0.028, 0.30 }, { 2480.0, 0.022, 0.26 }, { 3590.0, 0.016, 0.22 }, { 5210.0, 0.012, 0.16 } })
        t.ring (m);
    t.noise (2200.0, 9500.0, 0.0001, 0.0020, 0.9);
    t.press (1.3);
    return t.store16 (0.3);
}

// Four drums of one set, from high to low.
Values tom (double hz, double seconds, std::uint32_t seed)
{
    auto t = room (4.2 * seconds, seed);
    t.ring ({ hz, seconds, 1.0 }, 0.32, 0.050);
    t.ring ({ hz * 1.59, 0.45 * seconds, 0.26 }, 0.22, 0.045);
    t.ring ({ hz * 2.14, 0.32 * seconds, 0.16 }, 0.15, 0.040);
    t.ring ({ hz * 2.92, 0.16 * seconds, 0.10 });
    t.noise (1200.0, 7500.0, 0.0001, 0.0042, 1.8);
    t.noise (200.0, 1500.0, 0.001, 0.35 * seconds, 0.25);
    t.press (1.4);
    return t.store16 (0.28);
}

Values electronicTom (double hz, double seconds, std::uint32_t seed)
{
    auto t = room (4.4 * seconds, seed);
    t.ring ({ hz, seconds, 1.0 }, 1.9, 0.11 * std::sqrt (seconds / 0.13));
    t.ring ({ hz * 2.0, 0.6 * seconds, 0.16 }, 1.9, 0.10);
    t.noise (600.0, 6000.0, 0.0002, 0.35 * seconds, 0.45);
    t.noise (2000.0, 11000.0, 0.0001, 0.005, 1.2);
    t.press (1.3);
    return t.store16 (0.28);
}

// ---- Metal and hands

// One pair of hats: shut, half open and open.
Values hat (double seconds, double length, std::uint32_t seed)
{
    auto t = room (length, seed);
    t.metal (60, 3400.0, 7200.0, seconds, 0.70);
    t.metal (90, 7200.0, 12000.0, 1.25 * seconds, 1.40);
    t.metal (14, 1000.0, 3400.0, 0.8 * seconds, 0.30);
    t.noise (6500.0, 12000.0, 0.0006, seconds, 1.0);
    t.noise (3500.0, 12000.0, 0.0001, 0.005, 1.4);
    t.press (1.4);
    return t.store16 (0.25);
}

struct Hand { double when, level; };
template <std::size_t n>
Values claps (const std::array<Hand, n>& hands, double roomSeconds, double low, double length, std::uint32_t seed)
{
    auto t = room (length, seed);
    for (const auto& h : hands)
    {
        t.noise (low, 2.4 * low, 0.0002, 0.0052, 2.4 * h.level, h.when);
        t.noise (2.2 * low, 7.0 * low, 0.0001, 0.0030, 0.9 * h.level, h.when);
    }
    t.noise (0.85 * low, 3.4 * low, 0.002, roomSeconds, 1.1, hands.back().when);
    t.press (1.6);
    return t.store16 (0.3);
}

// Small and dry, played on the bow.
Values makeRide1()
{
    auto t = room (1.25, 0x1216);
    for (const Mode m : { Mode { 421.0, 0.40, 0.12 }, { 655.0, 0.50, 0.18 }, { 980.0, 0.42, 0.15 }, { 1490.0, 0.42, 0.20 }, { 2410.0, 0.40, 0.24 }, { 3420.0, 0.42, 0.36 }, { 4850.0, 0.34, 0.30 }, { 6350.0, 0.30, 0.20 } })
        t.ring (m);
    t.metal (70, 1600.0, 6500.0, 0.42, 0.45);
    t.metal (70, 6500.0, 12000.0, 0.55, 0.80);
    t.metal (34, 3000.0, 12000.0, 0.028, 1.0);
    t.noise (4500.0, 12000.0, 0.0001, 0.0036, 1.0);
    t.press (1.5);
    return t.store16 (0.45);
}

// The bell of it.
Values makeRide2()
{
    auto t = room (1.25, 0x1217);
    for (const Mode m : { Mode { 742.0, 0.45, 0.55 }, { 1180.0, 0.48, 0.70 }, { 1835.0, 0.40, 0.60 }, { 2760.0, 0.36, 0.50 }, { 3910.0, 0.30, 0.40 }, { 5480.0, 0.24, 0.26 } })
        t.ring (m);
    t.metal (70, 3000.0, 12000.0, 0.42, 0.60);
    t.noise (4000.0, 12000.0, 0.0001, 0.0030, 1.1);
    t.press (1.5);
    return t.store16 (0.45);
}

Values makeCrash()
{
    auto t = room (1.60, 0x1218);
    for (const Mode m : { Mode { 412.0, 0.50, 0.12 }, { 611.0, 0.55, 0.14 }, { 793.0, 0.50, 0.12 }, { 1092.0, 0.45, 0.10 } })
        t.ring (m);
    t.metal (44, 500.0, 2800.0, 0.50, 0.34);
    t.metal (150, 2800.0, 12000.0, 0.68, 1.0);
    t.noise (2800.0, 11000.0, 0.0030, 0.45, 1.15);
    t.noise (700.0, 3800.0, 0.012, 0.34, 0.22);
    t.noise (3000.0, 12000.0, 0.0001, 0.010, 1.3);
    t.press (1.7);
    return t.store16 (0.45);
}
} // namespace

std::span<const std::int16_t> recording (int sound)
{
    static const std::array<Values, user1> made {
        makeBass1(), makeBass2(), makeSnare1(), makeSnare2(), electronicSnare (172.0, 0.090, 1.0, 0x1205), electronicSnare (118.0, 0.150, 0.8, 0x1206), makeRim(), makeCowbell(),
        tom (176.0, 0.110, 0x1209), tom (139.0, 0.135, 0x120a), tom (108.0, 0.165, 0x120b), tom (82.0, 0.200, 0x120c),
        electronicTom (128.0, 0.105, 0x120d), electronicTom (98.0, 0.130, 0x120e), electronicTom (74.0, 0.155, 0x120f), electronicTom (54.0, 0.190, 0x1210),
        hat (0.026, 0.13, 0x1211), hat (0.085, 0.38, 0x1212), hat (0.210, 0.85, 0x1213),
        claps<4> ({ { { 0.0, 0.80 }, { 0.0105, 0.75 }, { 0.0200, 0.90 }, { 0.0305, 1.0 } } }, 0.060, 850.0, 0.34, 0x1214),
        claps<3> ({ { { 0.0, 0.90 }, { 0.0060, 0.70 }, { 0.0140, 1.0 } } }, 0.030, 1150.0, 0.20, 0x1215),
        makeRide1(), makeRide2(), makeCrash() };
    return sound >= 0 && sound < user1 ? std::span<const std::int16_t> (made[(std::size_t) sound]) : std::span<const std::int16_t> {};
}
} // namespace omega::sp12
