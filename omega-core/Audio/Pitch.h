#pragma once

#include <algorithm>
#include <cmath>

namespace omega
{
// Pitch helpers. Pitch control is 1 volt per octave, so a voltage is a number of octaves.

// The frequency a given number of octaves above (or below) a base frequency.
inline double frequencyFromOctaves (double baseHz, double octaves) noexcept
{
    return baseHz * std::exp2 (octaves);
}

// Octaves above 440 Hz for a MIDI note (note 69 is A440).
inline double octavesFromMidiNote (double note) noexcept
{
    return (note - 69.0) / 12.0;
}
} // namespace omega
