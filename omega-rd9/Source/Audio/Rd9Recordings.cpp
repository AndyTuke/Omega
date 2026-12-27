#include "Audio/Rd9Recordings.h"

#include <Audio/SixBit.h>
#include <Audio/StruckSound.h>

#include <vector>

namespace omega::rd9
{
namespace
{
constexpr int closedBytes = 8192, openBytes = 24576, cymbalBytes = 32768;

// The rings that stand out of a wash, few and faint low down and more towards the top, with no edge where they begin.
void rings (StruckSound& t, double life, double level)
{
    t.metal (4, 380.0, 900.0, life, 0.05 * level);
    t.metal (7, 900.0, 2200.0, life, 0.20 * level);
    t.metal (16, 2200.0, 5000.0, life, 0.60 * level);
    t.metal (40, 5000.0, 13000.0, life, level);
}

// A pair of thin 14 inch hats: a wide wash, some rings that stand out of it, and the stick. The top goes first.
std::vector<std::uint8_t> makeHat (int bytes, std::span<const Wash> octaves, double life, double ringing, double stick)
{
    StruckSound t (bytes, hatClock, 0x9ca7);
    t.wash (octaves, 0.0003);
    rings (t, life, ringing);
    t.noise (2000.0, 12000.0, 0.0001, 0.004, stick);
    t.flatten (0.012);
    t.press (1.4);
    return t.store (0.06, sixbit::encode);
}
constexpr Wash closedWash[] = { { 200, -18, 0.05 }, { 600, -15, 0.06 }, { 1200, -20, 0.07 }, { 2400, -14, 0.08 }, { 4800, 0, 0.12 }, { 9600, 1, 0.10 }, { 14000, 0, 0.09 } };
constexpr Wash openWash[] = { { 200, -20, 0.25 }, { 600, -14, 0.25 }, { 1200, -17, 0.3 }, { 2400, -16, 0.35 }, { 4800, 0, 0.5 }, { 9600, 3, 0.45 }, { 14000, 1, 0.38 } };

// A 16 inch crash: the low part speaks at once, the top opens up a few hundredths of a second after the blow and leaves first.
std::vector<std::uint8_t> makeCrash()
{
    StruckSound t (cymbalBytes, cymbalClock, 0xc4a5);
    constexpr Wash octaves[] = { { 120, -20, 0.4 }, { 250, -9, 0.4 }, { 600, -6, 0.5 }, { 1200, -18, 0.8 }, { 2400, -12, 0.8 }, { 4800, 0, 1.0 }, { 9600, 2, 0.8 }, { 13000, -1, 0.7 } };
    t.wash (octaves, 0.012);
    rings (t, 1.1, 0.8);
    t.noise (300.0, 4000.0, 0.0002, 0.030, 0.8); // the blow
    t.flatten (0.030);
    t.press (1.4);
    return t.store (0.07, sixbit::encode);
}

// A 20 inch ride struck with the tip of the stick: a clear ping of a few strong rings over a wash.
std::vector<std::uint8_t> makeRide()
{
    StruckSound t (cymbalBytes, cymbalClock, 0x71de);
    const Mode bell[] = { { 3340.0, 0.6, 0.20 }, { 4120.0, 0.55, 0.14 }, { 5310.0, 0.55, 0.20 }, { 6040.0, 0.5, 0.14 }, { 7230.0, 0.5, 0.16 }, { 1187.0, 0.6, 0.05 }, { 745.0, 0.6, 0.015 } };
    double angle = 0.0;
    for (const auto& m : bell)
        t.ring (m, 0.0, 0.02, 0.0, angle += 1.9);
    constexpr Wash octaves[] = { { 100, -20, 0.5 }, { 250, -15, 0.5 }, { 600, -12, 0.5 }, { 1200, -22, 0.8 }, { 2400, -16, 0.8 }, { 4800, -4, 0.8 }, { 9600, 5, 0.7 }, { 13000, 8, 0.6 } };
    t.wash (octaves, 0.002);
    rings (t, 0.9, 0.7);
    t.noise (1000.0, 12000.0, 0.0001, 0.006, 1.2);
    t.flatten (0.030);
    t.press (1.3);
    return t.store (0.15, sixbit::encode);
}
} // namespace

const Recordings& recordings()
{
    static const std::vector<std::uint8_t> closed = makeHat (closedBytes, closedWash, 0.10, 0.30, 0.25), open = makeHat (openBytes, openWash, 0.6, 0.45, 0.2), crash = makeCrash(), ride = makeRide();
    static const Recordings all { closed, open, crash, ride };
    return all;
}
} // namespace omega::rd9
