#pragma once

#include <Audio/MuLaw.h>
#include <Audio/Noise.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <span>
#include <vector>

// Our own drum recordings, made in code: each drum is worked out from how the real one vibrates (its modes, its rattle, the
// blow), then stored as 8-bit companded bytes, as an early sampled drum machine kept them, or as 16 bits. Slow: call it off the
// audio thread.
namespace omega
{
// One way a drum or a piece of metal vibrates.
struct Mode { double hz, seconds, level; };

// An octave of a cymbal's wash: its middle, how loud, and how soon it dies away.
struct Wash { double hz, decibels, seconds; };

// A sound being made: an empty chip at the speed it will be played, and things to add to it.
class StruckSound
{
public:
    StruckSound (int bytes, double rate, std::uint32_t seed) : sound ((size_t) bytes, 0.0), sampleRate (rate), hiss (seed) {}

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

    // A cymbal's wash: so many modes that they are noise, each octave with a loudness and a life of its own.
    void wash (std::span<const Wash> octaves, double rise)
    {
        for (const auto& o : octaves)
            noise (o.hz / 1.414, o.hz * 1.414, rise, o.seconds, std::pow (10.0, o.decibels / 20.0));
    }

    // Anything else: what() gives the sound at so many seconds, asked in order from `from` on.
    template <typename What>
    void add (What&& what, double from = 0.0)
    {
        for (auto i = at (from); i < sound.size(); ++i)
            sound[i] += what ((double) i / sampleRate - from);
    }
    double seconds() const { return (double) sound.size() / sampleRate; }

    // Rounds loud peaks, as a pushed preamp and tape do.
    void press (double drive)
    {
        const double top = loudest();
        for (auto& s : sound)
            s = std::tanh (drive * s / top);
    }

    // Brings every part up to the same loudness, for a chip whose machine lets the sound die away by itself.
    void flatten (double seconds)
    {
        const double step = 1.0 - std::exp (-1.0 / (seconds * sampleRate)), floor = 1.0e-3 * loudest();
        std::vector<double> size (sound.size());
        double now = std::fabs (sound.front());
        for (size_t i = 0; i < sound.size(); ++i)
            size[i] = now += step * (std::fabs (sound[i]) - now);
        for (size_t i = sound.size(); i-- > 0;) // and back, so that it does not lag
            size[i] = now += step * (size[i] - now);
        for (size_t i = 0; i < sound.size(); ++i)
            sound[i] /= size[i] + floor;
    }

    // Fades the end so the chip can stop, brings the loudest peak just under full and stores it.
    std::vector<std::uint8_t> store (double fadeShare, std::uint8_t (*encode) (float) = mulaw::encode) const
    {
        const auto done = finished (fadeShare);
        std::vector<std::uint8_t> bytes (done.size());
        for (size_t i = 0; i < done.size(); ++i)
            bytes[i] = encode (done[i]);
        bytes[0] = 0; // the converter rests on the first byte
        return bytes;
    }
    std::vector<std::int16_t> store16 (double fadeShare) const
    {
        const auto done = finished (fadeShare);
        std::vector<std::int16_t> values (done.size());
        for (size_t i = 0; i < done.size(); ++i)
            values[i] = (std::int16_t) std::lround (32767.0f * done[i]);
        return values;
    }

private:
    static constexpr double twoPi = 6.283185307179586;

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

    std::vector<float> finished (double fadeShare) const
    {
        const double top = loudest(), fade = fadeShare * (double) sound.size();
        std::vector<float> out (sound.size());
        for (size_t i = 0; i < sound.size(); ++i)
        {
            const double left = std::min (1.0, (double) (sound.size() - 1 - i) / fade);
            out[i] = (float) (0.97 * sound[i] / top * 0.5 * (1.0 - std::cos (0.5 * twoPi * left)));
        }
        return out;
    }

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
} // namespace omega
