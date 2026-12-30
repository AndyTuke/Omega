#include "Audio/VolcaSampleRecordings.h"

#include "Audio/VolcaSampleParams.h"

#include <Audio/StruckSound.h>

#include <array>
#include <functional>
#include <mutex>

namespace omega::volcasample
{
namespace
{
using Values = std::vector<std::int16_t>;
constexpr double twoPi = 6.283185307179586;

StruckSound room (double seconds, std::uint32_t seed) { return { (int) (seconds * machineRate), machineRate, 0x5a000u + seed }; }

// ---- Skins

// hz falls from `bend` above it; click and dirt are how hard it is hit and how much it is pushed.
Values kick (double hz, double seconds, double bend, double bendSeconds, double click, double dirt, std::uint32_t seed)
{
    auto t = room (std::min (1.4, 2.6 * seconds + 0.06), seed);
    t.ring ({ hz, seconds, 1.0 }, bend, bendSeconds);
    t.ring ({ hz * 1.9, 0.22 * seconds, 0.16 }, 0.5 * bend, 0.6 * bendSeconds);
    t.noise (900.0, 7000.0, 0.0001, 0.0028, 1.6 * click);
    t.ring ({ 1750.0, 0.0025, 0.5 * click });
    t.press (0.6 + dirt);
    return t.store16 (0.25);
}

Values snare (double hz, double skin, double wires, double brightness, double level, double dirt, std::uint32_t seed)
{
    auto t = room (std::min (0.9, 4.0 * std::max (skin, wires) + 0.03), seed);
    t.ring ({ hz, skin, 0.8 }, 0.35, 0.009);
    t.ring ({ hz * 1.78, 0.7 * skin, 0.5 }, 0.2, 0.009);
    t.ring ({ hz * 2.9, 0.3 * skin, 0.2 });
    t.noise (900.0 + 2200.0 * brightness, 8000.0 + 6000.0 * brightness, 0.0006, wires, 1.7 * level);
    t.noise (400.0, 3500.0, 0.0001, 0.012, 0.8 * level);
    t.noise (2000.0, 12000.0, 0.0001, 0.002, 0.8);
    t.press (0.7 + dirt);
    return t.store16 (0.3);
}

Values tom (double hz, double seconds, double bend, double skin, std::uint32_t seed)
{
    auto t = room (std::min (1.2, 3.5 * seconds), seed);
    t.ring ({ hz, seconds, 1.0 }, bend, 0.05);
    t.ring ({ hz * 1.59, 0.4 * seconds, 0.25 }, 0.6 * bend, 0.04);
    t.ring ({ hz * 2.14, 0.25 * seconds, 0.14 }, 0.3 * bend, 0.03);
    t.noise (300.0, 4000.0, 0.0001, 0.010, 0.9 * skin);
    t.noise (150.0, 1500.0, 0.002, 0.6 * seconds, 0.12 * skin);
    t.press (1.0);
    return t.store16 (0.35);
}

// ---- Hands and wood

Values clap (int hands, double spread, double tail, double lowHz, double highHz, std::uint32_t seed)
{
    auto t = room (0.05 + 4.0 * tail, seed);
    for (int i = 0; i < hands; ++i)
        t.noise (lowHz, highHz, 0.0002, i + 1 == hands ? 0.012 : 0.0045, 1.0, spread * i);
    t.noise (lowHz * 0.9, highHz * 0.8, 0.002, tail, 0.45, spread * (hands - 1));
    t.press (1.2);
    return t.store16 (0.4);
}

Values block (std::initializer_list<Mode> modes, double tick, double seconds, std::uint32_t seed)
{
    auto t = room (seconds, seed);
    for (const auto& m : modes)
        t.ring (m);
    t.noise (1200.0, 11000.0, 0.0001, 0.0014, tick);
    t.press (0.9);
    return t.store16 (0.3);
}

// ---- Metal

Values hat (double lowHz, double seconds, double length, double hiss, std::uint32_t seed)
{
    auto t = room (length, seed);
    t.metal (60, lowHz, 7500.0, 1.3 * seconds, 0.7);
    t.metal (60, 7500.0, 14200.0, seconds, 1.2);
    t.noise (6500.0, 14300.0, 0.0002, seconds, 0.9 * hiss);
    t.noise (3000.0, 14000.0, 0.0001, 0.003, 0.9);
    t.press (1.1);
    return t.store16 (0.3);
}

// Six squares beating against each other, the rhythm boxes' way to a cymbal.
Values boxHat (double hz, double seconds, double length, std::uint32_t seed)
{
    auto t = room (length, seed);
    constexpr double ratios[] { 1.0, 1.34, 1.61, 1.98, 2.43, 2.96 };
    for (const double r : ratios)
        for (int n = 1; n < 40; n += 2)
            if (const double at = hz * r * n; at > 4200.0 && at < 14300.0)
                t.ring ({ at, seconds, 1.0 / (0.4 * n + 1.0) }, 0.0, 0.02, 0.0, 1.7 * n);
    t.noise (7000.0, 14000.0, 0.0002, 0.7 * seconds, 0.6);
    return t.store16 (0.3);
}

Values cymbal (double lowHz, double seconds, double length, double ping, double swell, std::uint32_t seed)
{
    auto t = room (length, seed);
    t.metal (70, lowHz, 5000.0, seconds, 0.7);
    t.metal (90, 5000.0, 14000.0, 0.8 * seconds, 1.0);
    t.noise (5000.0, 13500.0, swell, 0.6 * seconds, 0.9);
    t.noise (2500.0, 14000.0, 0.0001, 0.008, 1.0);
    if (ping > 0.0)
        for (const double hz : { 3150.0, 4480.0, 5930.0, 7420.0 })
            t.ring ({ hz, 0.5 * seconds, 0.5 * ping });
    t.press (1.1);
    return t.store16 (0.45);
}

Values shaken (double lowHz, double highHz, double rise, double fall, std::uint32_t seed)
{
    auto t = room (rise + 5.0 * fall, seed);
    t.noise (lowHz, highHz, rise, fall, 1.0);
    return t.store16 (0.3);
}

// ---- Notes. Each is made of its overtones, so nothing folds back until the machine reads it faster.

enum class Wave { saw, square, organ, soft, pluck };
struct Tone { double hz; Wave wave; double seconds, brightness, level; };
void sing (StruckSound& t, const Tone& n, double detune = 0.0, double from = 0.0)
{
    constexpr double drawbars[] { 1.0, 0.8, 0.5, 0.4, 0.0, 0.25, 0.0, 0.2 };
    for (int h = 1; h <= 60; ++h)
    {
        const double hz = n.hz * h * (1.0 + detune);
        if (hz > 13500.0)
            break;
        double level = 1.0 / h, life = n.seconds;
        if (n.wave == Wave::square && h % 2 == 0) continue;
        if (n.wave == Wave::organ)
        {
            if (h > 8) break;
            level = drawbars[h - 1];
        }
        if (n.wave == Wave::soft) level = 1.0 / (h * h);
        if (n.wave == Wave::pluck) life = n.seconds / (1.0 + 0.25 * h);
        level *= std::exp (-std::max (0.0, hz / n.brightness - 1.0)); // a filter
        life /= 1.0 + 0.35 * hz / n.brightness;                       // that closes
        if (level > 1.0e-3)
            t.ring ({ hz, life, n.level * level }, 0.0, 0.02, from, detune * 900.0 * h);
    }
}
double noteHz (int midi) { return 440.0 * std::pow (2.0, (midi - 69) / 12.0); }

Values bass (int note, Wave wave, double seconds, double brightness, double sub, std::uint32_t seed)
{
    auto t = room (std::min (1.1, 2.5 * seconds), seed);
    sing (t, { noteHz (note), wave, seconds, brightness, 1.0 });
    if (sub > 0.0)
        t.ring ({ noteHz (note - 12), seconds, sub });
    t.press (1.2);
    return t.store16 (0.15);
}

Values stab (std::initializer_list<int> notes, Wave wave, double seconds, double brightness, double spread, std::uint32_t seed)
{
    auto t = room (std::min (1.3, 3.0 * seconds), seed);
    for (const int n : notes)
        for (const double detune : { -spread, spread })
            sing (t, { noteHz (n), wave, seconds, brightness, 0.5 }, detune);
    t.noise (500.0, 6000.0, 0.0001, 0.006, 0.4);
    t.press (1.0);
    return t.store16 (0.25);
}

// Two sines, one bending the other; what bends dies away first.
Values bell (double hz, double ratio, double depth, double seconds, double bendSeconds, std::uint32_t seed)
{
    auto t = room (std::min (1.6, 3.5 * seconds), seed);
    t.add ([=] (double s) { return std::exp (-s / seconds) * std::sin (twoPi * hz * s + depth * std::exp (-s / bendSeconds) * std::sin (twoPi * hz * ratio * s)); });
    return t.store16 (0.3);
}

// A voice: a buzz whose overtones stand out near the mouth's three resonances, sliding from one vowel to another.
struct Vowel { double hz[3]; };
constexpr Vowel ah { { 730, 1090, 2440 } }, oh { { 570, 840, 2410 } }, eh { { 530, 1840, 2480 } }, ee { { 270, 2290, 3010 } }, oo { { 300, 870, 2240 } };
Values voice (double hz, double glide, Vowel from, Vowel to, double seconds, double breath, std::uint32_t seed)
{
    auto t = room (seconds, seed);
    double angle = 0.0;
    t.add ([=] (double s) mutable
    {
        const double way = std::min (1.0, 2.0 * s / seconds), now = hz * (1.0 + glide * s / seconds + 0.008 * std::sin (twoPi * 5.5 * s));
        angle += twoPi * now / machineRate;
        double v = 0.0;
        for (int h = 1; h * now < 5000.0; ++h)
        {
            double level = 0.02 / h;
            for (int f = 0; f < 3; ++f)
            {
                const double at = from.hz[f] + way * (to.hz[f] - from.hz[f]), off = (h * now - at) / (70.0 + 40.0 * f);
                level += (f == 0 ? 1.0 : f == 1 ? 0.6 : 0.25) / (1.0 + off * off);
            }
            v += level * std::sin (angle * h);
        }
        return v * (1.0 - std::exp (-s / 0.012)) * std::min (1.0, 6.0 * (seconds - s) / seconds);
    });
    if (breath > 0.0)
        t.noise (2500.0, 9000.0, 0.004, 0.05, 6.0 * breath);
    t.press (1.0);
    return t.store16 (0.12);
}

// ---- Effects

// A tone sliding from one pitch to another, evenly to the ear.
Values slide (double fromHz, double toHz, double seconds, double wobble, double wobbleHz, bool square, std::uint32_t seed)
{
    auto t = room (seconds, seed);
    double angle = 0.0;
    t.add ([=] (double s) mutable
    {
        angle += twoPi * fromHz * std::pow (toHz / fromHz, s / seconds) * (1.0 + wobble * std::sin (twoPi * wobbleHz * s)) / machineRate;
        const double v = std::sin (angle);
        return (square ? std::tanh (6.0 * v) : v) * std::exp (-1.5 * s / seconds);
    });
    return t.store16 (0.2);
}

// Noise through a band that moves.
Values wind (double fromHz, double toHz, double seconds, double sharpness, bool rising, std::uint32_t seed)
{
    auto t = room (seconds, seed);
    WhiteNoise hiss (seed + 99u);
    double low = 0.0, band = 0.0;
    t.add ([=] (double s) mutable
    {
        const double g = 2.0 * std::sin (0.5 * twoPi * std::min (6500.0, fromHz * std::pow (toHz / fromHz, s / seconds)) / (2.0 * machineRate));
        for (int twice = 0; twice < 2; ++twice)
        {
            low += g * band;
            band += g * (hiss.next() - low - sharpness * band);
        }
        const double way = s / seconds;
        return band * (rising ? way * way : (1.0 - way) * (1.0 - way) * (1.0 - std::exp (-s / 0.004)));
    });
    return t.store16 (rising ? 0.01 : 0.1);
}

struct Recipe { const char* name; std::function<Values()> make; };
const std::array<Recipe, numPlaces>& recipes()
{
    static const std::array<Recipe, numPlaces> all { {
        // Bass drums
        { "Kick Punch", [] { return kick (52, 0.13, 3.2, 0.012, 0.7, 1.0, 0); } },
        { "Kick Deep", [] { return kick (44, 0.30, 2.0, 0.020, 0.2, 0.4, 1); } },
        { "Kick Boom", [] { return kick (48, 0.42, 1.2, 0.028, 0.12, 0.6, 2); } },
        { "Kick Tight", [] { return kick (62, 0.07, 4.0, 0.008, 1.0, 0.8, 3); } },
        { "Kick Hard", [] { return kick (54, 0.18, 5.0, 0.016, 0.9, 3.5, 4); } },
        { "Kick House", [] { return kick (50, 0.20, 3.4, 0.022, 0.5, 1.4, 5); } },
        { "Kick Old Box", [] { return kick (66, 0.12, 0.3, 0.010, 0.1, 0.1, 6); } },
        { "Kick Acoustic", [] { auto t = room (0.35, 7); t.ring ({ 68, 0.075, 1.0 }, 0.8, 0.015); t.ring ({ 121, 0.045, 0.4 }); t.ring ({ 187, 0.03, 0.22 });
                                 t.noise (1400, 6500, 0.0001, 0.005, 1.6); t.noise (150, 900, 0.001, 0.045, 0.4); t.press (1.2); return t.store16 (0.3); } },
        { "Kick Room", [] { auto t = room (0.6, 8); t.ring ({ 60, 0.11, 1.0 }, 1.4, 0.014); t.noise (1000, 6000, 0.0001, 0.004, 1.2); t.noise (120, 2600, 0.012, 0.11, 0.5); t.press (1.6); return t.store16 (0.4); } },
        { "Kick Knock", [] { return kick (74, 0.09, 1.6, 0.010, 0.8, 1.8, 9); } },
        { "Kick Crush", [] { return kick (47, 0.24, 6.0, 0.030, 1.0, 7.0, 10); } },
        { "Kick Sub", [] { return kick (38, 0.55, 0.8, 0.030, 0.0, 0.2, 11); } },
        // Snare drums
        { "Snare Crack", [] { return snare (196, 0.055, 0.075, 0.6, 1.0, 1.0, 12); } },
        { "Snare Fat", [] { return snare (158, 0.090, 0.120, 0.25, 0.9, 1.4, 13); } },
        { "Snare Snappy", [] { return snare (232, 0.035, 0.055, 0.9, 1.3, 0.8, 14); } },
        { "Snare Box", [] { return snare (180, 0.060, 0.100, 0.7, 0.7, 0.2, 15); } },
        { "Snare Brush", [] { return snare (190, 0.020, 0.090, 0.4, 1.8, 0.2, 16); } },
        { "Snare Dirty", [] { return snare (170, 0.070, 0.090, 0.35, 1.1, 5.0, 17); } },
        { "Snare Piccolo", [] { return snare (290, 0.060, 0.060, 0.8, 0.8, 0.7, 18); } },
        { "Snare Gate", [] { auto t = room (0.28, 19); t.ring ({ 176, 0.09, 0.9 }, 0.3, 0.01); t.ring ({ 312, 0.06, 0.4 }); t.noise (700, 9000, 0.0004, 0.5, 1.2); t.press (2.4); return t.store16 (0.10); } },
        { "Snare Rattle", [] { return snare (142, 0.050, 0.190, 0.55, 1.2, 0.9, 20); } },
        { "Snare Noise", [] { return snare (330, 0.018, 0.070, 1.0, 2.2, 1.0, 21); } },
        // Claps and sticks
        { "Clap", [] { return clap (4, 0.0105, 0.060, 900, 3600, 22); } },
        { "Clap Big", [] { return clap (5, 0.0130, 0.140, 700, 4200, 23); } },
        { "Clap Dry", [] { return clap (3, 0.0080, 0.020, 1100, 5200, 24); } },
        { "Rim", [] { return block ({ { 1690, 0.007, 1.0 }, { 480, 0.010, 0.7 }, { 2610, 0.004, 0.5 } }, 0.8, 0.08, 25); } },
        { "Side Stick", [] { return block ({ { 820, 0.013, 1.0 }, { 1740, 0.009, 0.6 }, { 3900, 0.005, 0.4 }, { 210, 0.03, 0.4 } }, 1.0, 0.14, 26); } },
        { "Finger Snap", [] { auto t = room (0.16, 27); t.ring ({ 2350, 0.007, 1.0 }); t.ring ({ 1480, 0.009, 0.5 }); t.noise (1500, 5200, 0.0003, 0.012, 1.4); t.noise (900, 4000, 0.004, 0.03, 0.2); return t.store16 (0.4); } },
        // Closed hats
        { "Hat Closed", [] { return hat (3200, 0.024, 0.13, 0.7, 28); } },
        { "Hat Tight", [] { return hat (4200, 0.011, 0.07, 0.8, 29); } },
        { "Hat Box Closed", [] { return boxHat (205, 0.020, 0.11, 30); } },
        { "Hat Crisp", [] { return hat (6000, 0.018, 0.10, 1.6, 31); } },
        { "Hat Foot", [] { auto t = room (0.16, 32); t.metal (60, 1100, 6500, 0.030, 1.0); t.noise (700, 7000, 0.003, 0.020, 0.6); return t.store16 (0.4); } },
        { "Hat Trash", [] { return hat (1500, 0.034, 0.18, 0.4, 33); } },
        // Open hats
        { "Hat Open", [] { return hat (3200, 0.17, 0.62, 0.6, 34); } },
        { "Hat Box Open", [] { return boxHat (205, 0.16, 0.60, 35); } },
        { "Hat Half Open", [] { return hat (2800, 0.080, 0.32, 0.7, 36); } },
        { "Hat Sizzle", [] { return hat (4600, 0.26, 0.85, 1.3, 37); } },
        { "Hat Dark Open", [] { auto t = room (0.6, 38); t.metal (90, 1400, 7000, 0.18, 1.0); t.noise (2500, 7000, 0.001, 0.14, 0.7); t.press (1.0); return t.store16 (0.35); } },
        { "Hat Long", [] { return hat (2400, 0.34, 1.10, 0.8, 39); } },
        // Toms
        { "Tom Low", [] { return tom (82, 0.20, 0.5, 0.6, 40); } },
        { "Tom Mid", [] { return tom (118, 0.17, 0.5, 0.6, 41); } },
        { "Tom High", [] { return tom (168, 0.14, 0.45, 0.6, 42); } },
        { "Tom Synth Low", [] { return tom (92, 0.24, 1.6, 0.0, 43); } },
        { "Tom Synth High", [] { return tom (190, 0.18, 1.6, 0.0, 44); } },
        { "Tom Noise", [] { return tom (108, 0.16, 1.0, 1.8, 45); } },
        // Hand drums and wood
        { "Conga Open", [] { return block ({ { 232, 0.11, 1.0 }, { 486, 0.045, 0.35 }, { 741, 0.03, 0.2 } }, 0.5, 0.42, 46); } },
        { "Conga Slap", [] { return block ({ { 285, 0.030, 0.8 }, { 1080, 0.018, 0.9 }, { 1720, 0.012, 0.6 }, { 2600, 0.008, 0.5 } }, 1.1, 0.18, 47); } },
        { "Conga Low", [] { return block ({ { 163, 0.14, 1.0 }, { 331, 0.055, 0.3 } }, 0.35, 0.52, 48); } },
        { "Bongo", [] { return block ({ { 418, 0.065, 1.0 }, { 912, 0.026, 0.4 }, { 1490, 0.016, 0.22 } }, 0.7, 0.26, 49); } },
        { "Wood Block", [] { return block ({ { 1130, 0.016, 1.0 }, { 2920, 0.008, 0.45 }, { 1660, 0.011, 0.35 } }, 0.5, 0.12, 50); } },
        { "Claves", [] { return block ({ { 2480, 0.022, 1.0 }, { 5060, 0.007, 0.2 } }, 0.2, 0.15, 51); } },
        // Small metal and shaken things
        { "Cowbell", [] { auto t = room (0.42, 52); for (const Mode m : { Mode { 541, 0.09, 1.0 }, { 808, 0.10, 1.0 }, { 1623, 0.05, 0.4 }, { 2424, 0.04, 0.35 }, { 2705, 0.035, 0.25 } }) t.ring (m); t.noise (1000, 6000, 0.0001, 0.003, 0.6); t.press (1.4); return t.store16 (0.35); } },
        { "Shaker", [] { return shaken (4800, 12500, 0.020, 0.030, 53); } },
        { "Tambourine", [] { auto t = room (0.34, 54); t.metal (60, 5200, 14000, 0.055, 1.0); t.metal (40, 6000, 14000, 0.060, 0.8, 0.016); t.noise (6000, 14000, 0.0002, 0.03, 0.5); return t.store16 (0.4); } },
        { "Triangle", [] { auto t = room (1.0, 55); for (const Mode m : { Mode { 3520, 0.30, 0.5 }, { 5210, 0.36, 1.0 }, { 8130, 0.26, 0.7 }, { 11400, 0.18, 0.5 } }) t.ring (m); return t.store16 (0.4); } },
        { "Agogo", [] { return block ({ { 912, 0.13, 1.0 }, { 2410, 0.08, 0.6 }, { 3790, 0.05, 0.3 }, { 5030, 0.03, 0.2 } }, 0.5, 0.45, 56); } },
        { "Maracas", [] { return shaken (6200, 13500, 0.004, 0.018, 57); } },
        // Cymbals
        { "Crash", [] { return cymbal (900, 0.55, 1.6, 0.0, 0.006, 58); } },
        { "Ride", [] { return cymbal (1700, 0.42, 1.2, 1.0, 0.003, 59); } },
        { "Ride Bell", [] { auto t = room (1.0, 60); for (const Mode m : { Mode { 812, 0.32, 0.5 }, { 1930, 0.36, 1.0 }, { 2874, 0.30, 0.8 }, { 4350, 0.24, 0.6 }, { 6120, 0.18, 0.4 } }) t.ring (m); t.metal (60, 3500, 13000, 0.2, 0.4); t.noise (3000, 12000, 0.0001, 0.002, 0.8); return t.store16 (0.4); } },
        { "Splash", [] { return cymbal (1900, 0.17, 0.60, 0.0, 0.002, 61); } },
        { "China", [] { return cymbal (420, 0.30, 1.0, 0.0, 0.014, 62); } },
        { "Crash Reversed", [] { auto v = cymbal (900, 0.45, 1.2, 0.0, 0.004, 63); std::reverse (v.begin(), v.end());
                                   for (size_t i = 0; i < 125; ++i) v[v.size() - 1 - i] = (std::int16_t) (v[v.size() - 1 - i] * (int) i / 125); // 4 ms
                                   return v; } },
        // Basses, all on a C
        { "Bass Saw", [] { return bass (36, Wave::saw, 0.40, 1100, 0.0, 64); } },
        { "Bass Square", [] { return bass (36, Wave::square, 0.40, 900, 0.0, 65); } },
        { "Bass Sub", [] { return bass (36, Wave::soft, 0.55, 300, 0.0, 66); } },
        { "Bass Pluck", [] { return bass (36, Wave::pluck, 0.45, 2600, 0.3, 67); } },
        { "Bass Acid", [] { return bass (36, Wave::saw, 0.22, 2800, 0.0, 68); } },
        { "Bass Organ", [] { return bass (36, Wave::organ, 0.50, 1500, 0.4, 69); } },
        // Stabs and chords, on a C but for the dub chord, on a G
        { "Stab Minor", [] { return stab ({ 60, 63, 67, 72 }, Wave::saw, 0.20, 2200, 0.004, 70); } },
        { "Stab Major", [] { return stab ({ 60, 64, 67, 72 }, Wave::saw, 0.20, 2200, 0.004, 71); } },
        { "Stab Seventh", [] { return stab ({ 60, 63, 67, 70, 74 }, Wave::saw, 0.24, 1600, 0.005, 72); } },
        { "Stab Rave", [] { return stab ({ 48, 60, 63, 67, 72 }, Wave::saw, 0.32, 5200, 0.009, 73); } },
        { "Organ Chord", [] { return stab ({ 60, 63, 67 }, Wave::organ, 0.40, 3000, 0.001, 74); } },
        { "Dub Chord", [] { return stab ({ 55, 58, 62, 65 }, Wave::square, 0.16, 900, 0.006, 75); } },
        { "Pad Fifth", [] { return stab ({ 48, 55, 60, 67 }, Wave::soft, 1.10, 2400, 0.006, 76); } },
        { "Hoover", [] { return stab ({ 48, 48, 36 }, Wave::saw, 0.55, 3600, 0.016, 77); } },
        // Keys, plucks and bells, on a C
        { "Electric Piano", [] { return bell (261.63, 1.0, 1.6, 0.40, 0.14, 78); } },
        { "Bell", [] { return bell (523.25, 3.5, 2.6, 0.55, 0.40, 79); } },
        { "Glass", [] { return bell (1046.5, 1.41, 1.2, 0.35, 0.22, 80); } },
        { "Pluck", [] { auto t = room (0.6, 81); sing (t, { noteHz (60), Wave::pluck, 0.35, 4200, 1.0 }); t.noise (800, 6000, 0.0001, 0.002, 0.5); return t.store16 (0.3); } },
        { "Marimba", [] { return block ({ { 261.63, 0.16, 1.0 }, { 1031, 0.035, 0.35 }, { 2410, 0.012, 0.2 } }, 0.25, 0.60, 82); } },
        { "Kalimba", [] { return block ({ { 523.25, 0.22, 1.0 }, { 2900, 0.030, 0.30 }, { 5310, 0.012, 0.15 } }, 0.3, 0.75, 83); } },
        // Voices
        { "Voice Ah", [] { return voice (196, 0.0, ah, ah, 0.55, 0.0, 84); } },
        { "Voice Ooh", [] { return voice (233, 0.0, oo, oo, 0.60, 0.0, 85); } },
        { "Voice Yeah", [] { return voice (175, -0.12, ee, ah, 0.42, 0.0, 86); } },
        { "Voice Hey", [] { return voice (208, -0.20, eh, ee, 0.30, 0.5, 87); } },
        { "Voice Low", [] { return voice (98, -0.10, oh, oo, 0.50, 0.0, 88); } },
        { "Voice Huh", [] { return voice (147, -0.35, ah, oh, 0.20, 0.8, 89); } },
        // Effects
        { "Zap", [] { return slide (6500, 60, 0.16, 0.0, 0.0, false, 90); } },
        { "Laser", [] { return slide (4200, 220, 0.42, 0.0, 0.0, true, 91); } },
        { "Siren", [] { return slide (620, 620, 0.90, 0.28, 4.4, true, 92); } },
        { "Blip", [] { return slide (1320, 1320, 0.07, 0.0, 0.0, true, 93); } },
        { "Riser", [] { return wind (260, 6200, 1.40, 0.35, true, 94); } },
        { "Fall", [] { return wind (6000, 180, 1.20, 0.35, false, 95); } },
        { "Scratch", [] { return wind (700, 2600, 0.16, 0.18, false, 96); } },
        { "Noise Burst", [] { return shaken (300, 14000, 0.0002, 0.060, 97); } },
        { "Vinyl", [] { auto t = room (1.0, 98); WhiteNoise dust (4711u); t.add ([dust, held = 0.0] (double) mutable { const double v = dust.next(); held = 0.5 * held + (std::fabs (v) > 0.9985 ? 2.0 * v : 0.0); return held + 0.02 * dust.next(); }); return t.store16 (0.02); } },
        { "Robot", [] { auto t = room (0.5, 99); t.add ([] (double s) { return std::sin (twoPi * 110 * s) * std::sin (twoPi * 733 * s + 3.0 * std::sin (twoPi * 55 * s)) * std::exp (-s / 0.3); }); t.press (1.5); return t.store16 (0.2); } },
    } };
    return all;
}
} // namespace

const char* recordingName (int place) noexcept
{
    static const auto& all = recipes();
    return all[(size_t) std::clamp (place, 0, numPlaces - 1)].name;
}

std::span<const std::int16_t> recording (int place)
{
    static std::array<std::once_flag, numPlaces> made;
    static std::array<Values, numPlaces> values;
    const auto i = (size_t) std::clamp (place, 0, numPlaces - 1);
    std::call_once (made[i], [i] { values[i] = recipes()[i].make(); });
    return values[i];
}
} // namespace omega::volcasample
