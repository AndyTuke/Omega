#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

// The plain 6-bit code of the cymbals in drum machines of about 1983: 64 even steps, here from the middle outwards so that
// silence is code 0. Their recordings were kept loud from beginning to end, and an envelope let them die away afterwards.
namespace omega::sixbit
{
constexpr float decode (std::uint8_t code) noexcept
{
    const int level = code & 63;
    return (float) (level < 32 ? level : level - 64) / 32.0f;
}
inline std::uint8_t encode (float value) noexcept
{
    return (std::uint8_t) (std::clamp ((int) std::lround (value * 32.0f), -32, 31) & 63);
}
} // namespace omega::sixbit
