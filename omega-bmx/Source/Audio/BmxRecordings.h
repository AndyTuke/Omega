#pragma once

#include <cstdint>
#include <span>

namespace omega::bmx
{
// The memory chips, one per recording and as long as the original's.
enum Recording
{
    bassChip, snareChip, hatChip, highTomChip, lowTomChip, rideChip, crashChip, tambourineChip, rimshotChip, shakerChip, clapsChip,
    numRecordings
};

// Our own sounds, not the original's (omega-core/Audio/StruckSound.h). Made once per program, on first use, so ask for one
// before playing.
std::span<const std::uint8_t> recording (Recording);
} // namespace omega::bmx
