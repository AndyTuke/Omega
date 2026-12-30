#pragma once

#include <cstdint>
#include <span>

namespace omega::volcabeats
{
// Our own clap, claves, agogo and crash, as 8-bit bytes at 31.25 kHz. Made the first time they are asked for: off the audio thread.
std::span<const std::uint8_t> recording (int which);
} // namespace omega::volcabeats
