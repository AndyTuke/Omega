#pragma once

#include <cstdint>
#include <span>

namespace omega::rd9
{
// The clocks the cymbals are read at with TUNE in the middle, which they are made for.
inline constexpr double hatClock = 30000.0, cymbalClock = 33000.0;

// Our own cymbals, made in code the first time they are asked for: slow, so never on the audio thread. The original's are
// recordings of real ones in its memory chips, which are not ours to use; these are as long, and in the same 6-bit code.
struct Recordings
{
    std::span<const std::uint8_t> closedHat, openHat, crash, ride;
};
const Recordings& recordings();
} // namespace omega::rd9
