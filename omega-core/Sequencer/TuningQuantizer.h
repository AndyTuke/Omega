#pragma once

#include <array>
#include <cmath>

namespace omega
{
// The Subharmonicon's QUANTIZE button: a pitch voltage (1 V per octave) snapped to a tuning.
//   et12 - the twelve semitones, equal tempered       et8 - the major scale's notes, equal tempered
//   ji12 - the twelve notes in just intonation         ji8 - the major scale's notes, just intonation
// The just ratios are the usual five-limit ones, so a chord in them has no beating.
enum class Tuning { off, et12, et8, ji12, ji8 };

inline constexpr std::array<const char*, 5> tuningNames { "Off", "12-ET", "8-ET", "12-JI", "8-JI" };

namespace detail
{
inline constexpr std::array<double, 12> justChromatic { 1.0, 16.0 / 15.0, 9.0 / 8.0, 6.0 / 5.0, 5.0 / 4.0, 4.0 / 3.0,
                                                        45.0 / 32.0, 3.0 / 2.0, 8.0 / 5.0, 5.0 / 3.0, 9.0 / 5.0, 15.0 / 8.0 };
inline constexpr std::array<double, 7> justMajor { 1.0, 9.0 / 8.0, 5.0 / 4.0, 4.0 / 3.0, 3.0 / 2.0, 5.0 / 3.0, 15.0 / 8.0 };
inline constexpr std::array<int, 7> majorSemitones { 0, 2, 4, 5, 7, 9, 11 };

// Nearest of a set of notes (given as octave fractions, ascending, starting at 0) within the octave.
template <size_t N>
float nearest (float volts, const std::array<double, N>& notes) noexcept
{
    const double octave = std::floor ((double) volts);
    const double within = (double) volts - octave;
    double best = 0.0, bestDistance = 1.0e9;
    for (size_t i = 0; i <= N; ++i)
    {
        const double note = i < N ? notes[i] : 1.0; // the next octave's root
        const double distance = std::fabs (within - note);
        if (distance < bestDistance)
        {
            bestDistance = distance;
            best = note;
        }
    }
    return (float) (octave + best);
}
} // namespace detail

inline float quantizeTuning (float volts, Tuning tuning) noexcept
{
    switch (tuning)
    {
        case Tuning::off:  return volts;
        case Tuning::et12: return std::round (volts * 12.0f) / 12.0f;
        case Tuning::et8:
        {
            std::array<double, 7> notes {};
            for (size_t i = 0; i < 7; ++i)
                notes[i] = detail::majorSemitones[i] / 12.0;
            return detail::nearest (volts, notes);
        }
        case Tuning::ji12:
        {
            std::array<double, 12> notes {};
            for (size_t i = 0; i < 12; ++i)
                notes[i] = std::log2 (detail::justChromatic[i]);
            return detail::nearest (volts, notes);
        }
        case Tuning::ji8:
        {
            std::array<double, 7> notes {};
            for (size_t i = 0; i < 7; ++i)
                notes[i] = std::log2 (detail::justMajor[i]);
            return detail::nearest (volts, notes);
        }
    }
    return volts;
}
} // namespace omega
