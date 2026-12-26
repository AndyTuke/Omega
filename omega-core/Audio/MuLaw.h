#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

// The 8-bit companded code of early sampled drum machines: a sign, eight chords (each twice as loud as the one below)
// and sixteen steps in each, so quiet sounds are stored finely and loud ones coarsely. This is the law of the AM6070
// and DAC-76 converters (mu = 255), full scale 8031. Bit 7 is the sign, 1 for positive; codes are not inverted.
namespace omega::mulaw
{
constexpr float fullScale = 8031.0f;

// What the converter puts out for a code, -1 to +1.
constexpr float decode (std::uint8_t code) noexcept
{
    const int chord = code >> 4 & 7, step = code & 15;
    const int level = ((2 * step + 33) << chord) - 33;
    return (float) ((code & 0x80) != 0 ? level : -level) / fullScale;
}

// The code nearest to a value. Silence is code 0.
inline std::uint8_t encode (float value) noexcept
{
    const float level = std::min (std::fabs (value), 1.0f) * fullScale + 33.0f;
    const int chord = std::clamp ((int) std::floor (std::log2 (level / 32.0f)), 0, 7);
    const int step = std::clamp ((int) std::lround ((level / (float) (1 << chord) - 33.0f) * 0.5f), 0, 15);
    const auto code = (std::uint8_t) (chord << 4 | step);
    return code == 0 || value < 0.0f ? code : (std::uint8_t) (code | 0x80);
}
} // namespace omega::mulaw
