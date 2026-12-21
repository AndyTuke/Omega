#pragma once

#include <algorithm>
#include <cmath>

namespace omega
{
// How a knob's travel (0 to 1) maps to a time, frequency or rate. Panel knobs for times and
// frequencies are exponential: equal turns are equal ratios, which is how the originals feel.

// lo at 0, hi at 1, constant ratio per unit of travel.
inline double mapExponential (double travel, double lo, double hi) noexcept
{
    return lo * std::pow (hi / lo, std::clamp (travel, 0.0, 1.0));
}

// Octaves the knob spans above lo: the same thing as mapExponential(lo, lo * 2^octaves).
inline double mapOctaves (double travel, double lo, double octaves) noexcept
{
    return lo * std::exp2 (std::clamp (travel, 0.0, 1.0) * octaves);
}

// -1 to +1 with the centre detent exactly 0 (a bipolar amount knob).
inline float bipolar (float travel) noexcept { return std::clamp (travel * 2.0f - 1.0f, -1.0f, 1.0f); }

// A +/-5 V CV into a stepped 1-16 divider knob: 5 V moves the choice across the whole range.
inline int offsetDivision (int division, float volts, int lo = 1, int hi = 16) noexcept
{
    return std::clamp (division + (int) std::lround (volts * (float) (hi - lo) / 5.0f), lo, hi);
}
} // namespace omega
