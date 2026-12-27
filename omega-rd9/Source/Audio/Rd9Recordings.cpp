#include "Audio/Rd9Recordings.h"

#include <Audio/SixBit.h>
#include <Audio/StruckSound.h>

#include <vector>

namespace omega::rd9
{
namespace
{
constexpr int closedBytes = 8192, openBytes = 24576, cymbalBytes = 32768;

// A pair of thin 14 inch hats: hiss more than ring. The same pair open and closed, so the two belong together.
std::vector<std::uint8_t> makeHat (int bytes, double seconds, double edge)
{
    StruckSound t (bytes, hatClock, 0x9ca7);
    t.metal (90, 3300.0, 13500.0, seconds * 2.0, 0.9);
    t.metal (24, 700.0, 3300.0, seconds, 0.16);
    t.noise (6500.0, 13500.0, 0.0003, seconds * 1.6, 0.9);
    t.noise (2500.0, 9000.0, 0.0001, edge, 0.9); // the stick
    t.flatten (0.012);
    t.press (1.6);
    return t.store (0.06, sixbit::encode);
}

// A 16 inch crash: every mode at once, the top arriving a few thousandths of a second after the blow and leaving first.
std::vector<std::uint8_t> makeCrash()
{
    StruckSound t (cymbalBytes, cymbalClock, 0xc4a5);
    t.metal (220, 420.0, 14000.0, 0.9, 0.6);
    t.metal (120, 4000.0, 15000.0, 1.2, 0.9);
    t.metal (14, 230.0, 600.0, 0.7, 0.14);
    t.noise (5000.0, 15000.0, 0.004, 0.60, 2.4);
    t.noise (1200.0, 5000.0, 0.001, 0.30, 0.5);
    t.noise (3000.0, 9000.0, 0.0001, 0.006, 0.8);
    t.flatten (0.030);
    t.press (1.5);
    return t.store (0.15, sixbit::encode);
}

// A 20 inch ride struck with the tip of the stick: a clear ping over a wash.
std::vector<std::uint8_t> makeRide()
{
    StruckSound t (cymbalBytes, cymbalClock, 0x71de);
    const Mode bell[] = { { 2960.0, 0.55, 0.42 }, { 3871.0, 0.50, 0.34 }, { 4713.0, 0.40, 0.30 }, { 5907.0, 0.35, 0.26 }, { 7230.0, 0.30, 0.20 }, { 1187.0, 0.45, 0.12 }, { 611.0, 0.60, 0.10 } };
    double angle = 0.0;
    for (const auto& m : bell)
        t.ring (m, 0.0, 0.02, 0.0, angle += 1.9);
    t.metal (130, 2500.0, 14000.0, 1.1, 0.75);
    t.metal (12, 340.0, 1200.0, 0.8, 0.10);
    t.noise (6000.0, 14000.0, 0.003, 0.50, 0.7);
    t.noise (4000.0, 12000.0, 0.0001, 0.004, 1.2);
    t.flatten (0.030);
    t.press (1.3);
    return t.store (0.15, sixbit::encode);
}
} // namespace

const Recordings& recordings()
{
    static const std::vector<std::uint8_t> closed = makeHat (closedBytes, 0.35, 0.003), open = makeHat (openBytes, 0.70, 0.003), crash = makeCrash(), ride = makeRide();
    static const Recordings all { closed, open, crash, ride };
    return all;
}
} // namespace omega::rd9
