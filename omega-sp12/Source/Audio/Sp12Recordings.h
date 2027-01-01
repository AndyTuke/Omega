#pragma once

#include <cstdint>
#include <span>

namespace omega::sp12
{
// The sounds it is made with, one for each place of the first three banks; the last bank is empty. Our own, not the original's:
// each is worked out from how the real drum vibrates. Made once per program, on first use, so ask for one before playing.
std::span<const std::int16_t> recording (int sound);
} // namespace omega::sp12
