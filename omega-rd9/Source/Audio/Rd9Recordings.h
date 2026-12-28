#pragma once

#include <cstdint>
#include <span>

namespace omega::rd9
{
// The clocks the cymbals are read at with TUNE in the middle, which they are made for.
inline constexpr double hatClock = 30000.0, cymbalClock = 36000.0;

// Real cymbals, given to everyone under CC0 (docs/rd9/design.md says whose), as the original's are: as long as its own and in
// the same 6-bit code. tools/recordings/make-rd9.py makes the chips. The original's own recordings are not ours to use.
struct Recordings
{
    std::span<const std::uint8_t> closedHat, openHat, crash, ride;
};
const Recordings& recordings();
} // namespace omega::rd9
