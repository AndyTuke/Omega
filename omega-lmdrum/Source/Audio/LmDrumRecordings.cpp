#include "Audio/LmDrumRecordings.h"

#include <Audio/MuLaw.h>
#include <Audio/Noise.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace omega::lmdrum
{
namespace
{
constexpr double twoPi = 6.283185307179586;

// One way a drum or a piece of metal vibrates.
struct Mode { double hz, seconds, level; };

// A sound being made: an empty chip at the speed it will be played, and things to add to it.
class Take
{
public:
    Take (int bytes, double rate, std::uint32_t seed) : sound ((size_t) bytes, 0.0), sampleRate (rate), hiss (seed) {}

    // A mode that starts with the blow. A struck skin is stretched, so it starts sharp by `bend` and falls back in `bendSeconds`.
    void ring (Mode m, double bend = 0.0, double bendSeconds = 0.02, double from = 0.0, double angle = 0.0)
    {
        if (m.hz * (1.0 + bend) > 0.46 * sampleRate)
            return;
        for (auto i = at (from); i < sound.size(); ++i)
        {
            const double t = (double) i / sampleRate - from;
            sound[i] += m.level * std::sin (angle) * std::exp (-t / m.seconds);
            angle += twoPi * m.hz * (1.0 + bend * std::exp (-t / bendSeconds)) / sampleRate;
        }
    }

    // Noise between two frequencies, rising in `rise` and dying away in `seconds`.
    void noise (double lowHz, double highHz, double rise, double seconds, double level, double from = 0.0)
    {
        Band band (lowHz, std::min (highHz, 0.46 * sampleRate), sampleRate);
        for (int i = 0; i < 400; ++i)
            band.next (hiss.next()); // running already when it is let through
        for (auto i = at (from); i < sound.size(); ++i)
        {
            const double t = (double) i / sampleRate - from;
            sound[i] += level * band.next (hiss.next()) * (1.0 - std::exp (-t / rise)) * std::exp (-t / seconds);
        }
    }

    // Metal: many modes at once, spread at random between two frequencies, the high ones dying first. They start
    // out of step, or they would all add up in one spike at the blow.
    void metal (int count, double lowHz, double highHz, double seconds, double level, double from = 0.0)
    {
        for (int i = 0; i < count; ++i)
        {
            const double place = ((double) i + 0.5 + 0.45 * hiss.next()) / count;
            const double hz = lowHz * std::pow (highHz / lowHz, place);
            const double life = seconds * (0.75 + 0.35 * hiss.next()) * std::pow (lowHz / hz, 0.35);
            ring ({ hz, life, level * (0.6 + 0.4 * hiss.next()) / std::sqrt ((double) count) }, 0.0, 0.02, from, twoPi * hiss.next());
        }
    }

    // Rounds loud peaks, as a pushed preamp and tape do.
    void press (double drive)
    {
        const double top = loudest();
        for (auto& s : sound)
            s = std::tanh (drive * s / top);
    }

    // Fades the end so the chip can stop, brings the loudest peak just under full and stores it.
    std::vector<std::uint8_t> store (double fadeShare) const
    {
        const double top = loudest(), fade = fadeShare * (double) sound.size();
        std::vector<std::uint8_t> bytes (sound.size());
        for (size_t i = 0; i < sound.size(); ++i)
        {
            const double left = std::min (1.0, (double) (sound.size() - 1 - i) / fade);
            bytes[i] = mulaw::encode ((float) (0.97 * sound[i] / top * 0.5 * (1.0 - std::cos (0.5 * twoPi * left))));
        }
        bytes[0] = 0; // the converter rests on the first byte
        return bytes;
    }

private:
    // A gentle band: two poles at each side.
    struct Band
    {
        Band (double low, double high, double rate) : l (1.0 - std::exp (-twoPi * low / rate)), h (1.0 - std::exp (-twoPi * high / rate)) {}
        double next (double x)
        {
            top1 += h * (x - top1);
            top2 += h * (top1 - top2);
            low1 += l * (top2 - low1);
            const double once = top2 - low1;
            low2 += l * (once - low2);
            return once - low2;
        }
        double l, h, top1 = 0.0, top2 = 0.0, low1 = 0.0, low2 = 0.0;
    };

    size_t at (double seconds) const { return (size_t) (seconds * sampleRate); }
    double loudest() const
    {
        double top = 1.0e-9;
        for (const double s : sound)
            top = std::max (top, std::fabs (s));
        return top;
    }

    std::vector<double> sound;
    double sampleRate;
    WhiteNoise hiss;
};

// Lengths are the original's: 4096 bytes a chip, two chips for a tom, four for the hi-hat, eight for a cymbal. The speeds are
// those the knobs' starting positions give.
constexpr int chip = 4096;
constexpr double shared = 35000.0, snareRate = 28700.0, tomRate = 34340.0, congaRate = 31710.0;

// A dry, tight studio kick: the skin falling to its note, the shell above it, and the felt beater.
std::vector<std::uint8_t> makeBass()
{
    Take t (chip, shared, 0x1b45);
    t.ring ({ 58.0, 0.060, 1.0 }, 1.1, 0.014);
    t.ring ({ 112.0, 0.026, 0.45 }, 0.5, 0.010);
    t.ring ({ 187.0, 0.016, 0.22 });
    t.ring ({ 410.0, 0.007, 0.16 });
    t.noise (900.0, 4200.0, 0.0002, 0.0035, 2.2);
    t.noise (150.0, 900.0, 0.0008, 0.016, 0.45);
    t.press (1.5);
    return t.store (0.25);
}

// The crack of the stick, two heads close in pitch, and the wires, which answer a moment later and last longest.
std::vector<std::uint8_t> makeSnare()
{
    Take t (chip, snareRate, 0x53a2);
    t.ring ({ 186.0, 0.036, 0.85 }, 0.25, 0.012);
    t.ring ({ 331.0, 0.028, 0.60 }, 0.12, 0.010);
    t.ring ({ 478.0, 0.018, 0.28 });
    t.ring ({ 655.0, 0.013, 0.20 });
    t.ring ({ 912.0, 0.010, 0.14 });
    t.noise (1400.0, 9000.0, 0.0001, 0.0045, 2.0);
    t.noise (1900.0, 8500.0, 0.0025, 0.044, 1.75);
    t.noise (500.0, 2200.0, 0.0015, 0.030, 0.9);
    t.press (1.8);
    return t.store (0.22);
}

// The stick laid across the rim: hard wood, over almost at once.
std::vector<std::uint8_t> makeSidestick()
{
    Take t (chip, snareRate, 0x7001);
    t.ring ({ 495.0, 0.012, 0.55 });
    t.ring ({ 1720.0, 0.0085, 1.0 });
    t.ring ({ 2480.0, 0.0060, 0.55 });
    t.ring ({ 3630.0, 0.0040, 0.35 });
    t.ring ({ 210.0, 0.018, 0.22 });
    t.noise (1500.0, 9000.0, 0.0001, 0.0018, 1.6);
    t.noise (300.0, 3000.0, 0.001, 0.022, 0.12);
    return t.store (0.3);
}

// Two cymbals left open against each other. The closed hi-hat is the same recording, cut short by the hi-hat's amplifier.
std::vector<std::uint8_t> makeHat()
{
    Take t (4 * chip, shared, 0x4a7);
    t.metal (90, 2900.0, 15800.0, 0.42, 1.0);
    t.metal (14, 850.0, 2900.0, 0.12, 0.13);
    t.noise (6500.0, 15000.0, 0.0008, 0.34, 0.95);
    t.noise (3500.0, 14000.0, 0.0001, 0.006, 1.4);
    t.press (1.4);
    return t.store (0.18);
}

// A dead, close-miked tom. The numbers are a round skin's own series, pulled down by the air under it.
std::vector<std::uint8_t> makeTom()
{
    Take t (2 * chip, tomRate, 0x70a);
    const double hz = 118.0;
    t.ring ({ hz, 0.105, 1.0 }, 0.22, 0.030);
    t.ring ({ hz * 1.50, 0.060, 0.42 }, 0.12, 0.025);
    t.ring ({ hz * 1.98, 0.042, 0.26 }, 0.08, 0.020);
    t.ring ({ hz * 2.44, 0.030, 0.17 });
    t.ring ({ hz * 3.16, 0.020, 0.12 });
    t.ring ({ hz * 4.70, 0.011, 0.10 });
    t.noise (1000.0, 6000.0, 0.0001, 0.0045, 1.4);
    t.noise (200.0, 1400.0, 0.001, 0.034, 0.32);
    t.press (1.3);
    return t.store (0.2);
}

// An open tone: the fingers' slap, then a clear note with little above it.
std::vector<std::uint8_t> makeConga()
{
    Take t (2 * chip, congaRate, 0xc06);
    const double hz = 208.0;
    t.ring ({ hz, 0.078, 1.0 }, 0.045, 0.012);
    t.ring ({ hz * 1.62, 0.030, 0.30 });
    t.ring ({ hz * 2.52, 0.026, 0.30 });
    t.ring ({ hz * 3.71, 0.015, 0.20 });
    t.ring ({ hz * 5.25, 0.009, 0.14 });
    t.noise (1100.0, 6500.0, 0.0001, 0.0040, 1.3);
    t.noise (350.0, 1500.0, 0.0006, 0.012, 0.35);
    return t.store (0.2);
}

// The stick's ping on a heavy cymbal, over a low wash that is slower to speak.
std::vector<std::uint8_t> makeRide()
{
    Take t (8 * chip, shared, 0x21de);
    for (const Mode m : { Mode { 3240.0, 0.34, 0.34 }, { 4115.0, 0.30, 0.30 }, { 5380.0, 0.26, 0.34 }, { 6890.0, 0.20, 0.24 }, { 8630.0, 0.15, 0.20 },
                          { 612.0, 0.45, 0.08 }, { 947.0, 0.50, 0.09 }, { 1510.0, 0.42, 0.08 } })
        t.ring (m);
    t.metal (90, 1700.0, 15000.0, 0.45, 0.60);
    t.metal (30, 2600.0, 12000.0, 0.035, 1.0);
    t.noise (3500.0, 13000.0, 0.030, 0.45, 0.30);
    t.noise (4000.0, 15000.0, 0.0001, 0.0045, 1.1);
    t.press (1.4);
    return t.store (0.35);
}

// A thin cymbal hit hard on its edge: everything at once, the low part blooming after the blow.
std::vector<std::uint8_t> makeCrash()
{
    Take t (8 * chip, shared, 0xc4a5);
    t.metal (130, 420.0, 15500.0, 0.60, 1.0);
    t.noise (2200.0, 14500.0, 0.0030, 0.33, 1.25);
    t.noise (700.0, 4000.0, 0.016, 0.42, 0.65);
    t.noise (3000.0, 15000.0, 0.0001, 0.010, 1.2);
    t.press (1.3);
    return t.store (0.4);
}

// Steel beads dragged round a cylinder: many small ticks, thickest in the middle of the stroke.
std::vector<std::uint8_t> makeCabasa()
{
    Take t (chip, shared, 0xcaba);
    t.noise (4200.0, 15000.0, 0.012, 0.022, 1.0);
    WhiteNoise where (0xbead);
    for (int i = 0; i < 85; ++i)
    {
        const double at = 0.004 + 0.075 * std::pow (0.5 + 0.5 * where.next(), 1.25);
        const double swell = std::sin (0.5 * twoPi * std::min (1.0, at / 0.080));
        t.ring ({ 8800.0 + 4300.0 * where.next(), 0.0016, 0.55 * swell * (0.6 + 0.4 * where.next()) }, 0.0, 0.02, at);
    }
    return t.store (0.2);
}

// Pairs of small discs: they clash at the blow and again as they fall back.
std::vector<std::uint8_t> makeTambourine()
{
    Take t (chip, shared, 0x7a3b);
    t.metal (34, 5200.0, 15600.0, 0.046, 1.0);
    t.metal (22, 5600.0, 15000.0, 0.030, 0.55, 0.011);
    t.metal (18, 6100.0, 15000.0, 0.026, 0.40, 0.025);
    t.noise (6000.0, 15000.0, 0.0003, 0.028, 0.60);
    t.noise (3000.0, 9000.0, 0.0001, 0.0025, 0.60);
    t.ring ({ 420.0, 0.009, 0.14 });
    t.press (1.4);
    return t.store (0.25);
}

// A mounted cowbell: two strong notes that do not agree, and a clank above them.
std::vector<std::uint8_t> makeCowbell()
{
    Take t (chip, shared, 0xc0b);
    for (const Mode m : { Mode { 562.0, 0.060, 0.80 }, { 845.0, 0.052, 1.0 }, { 1390.0, 0.026, 0.30 }, { 2015.0, 0.022, 0.34 }, { 2860.0, 0.016, 0.24 },
                          { 3710.0, 0.011, 0.20 }, { 5240.0, 0.008, 0.14 } })
        t.ring (m);
    t.noise (1800.0, 9000.0, 0.0001, 0.0022, 1.1);
    return t.store (0.3);
}

// Several people, never quite together, in a small room.
std::vector<std::uint8_t> makeClaps()
{
    Take t (chip, shared, 0xc1a9);
    const std::array<std::array<double, 2>, 5> hands {{ { 0.0, 0.75 }, { 0.0065, 0.60 }, { 0.0125, 0.85 }, { 0.0190, 0.70 }, { 0.0245, 1.0 } }};
    for (const auto& [when, level] : hands)
    {
        t.noise (850.0, 2600.0, 0.0002, 0.0038, 2.2 * level, when);
        t.noise (2200.0, 9000.0, 0.0001, 0.0028, 0.9 * level, when);
    }
    t.noise (800.0, 3600.0, 0.002, 0.026, 0.95, 0.0245);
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
