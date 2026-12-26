#pragma once

#include <cstdint>
#include <span>

namespace omega::lmdrum
{
// The memory chips, one per recording and as long as the original's.
enum Recording
{
    bassChip, snareChip, sidestickChip, hatChip, tomChip, congaChip, rideChip, crashChip, cabasaChip, tambourineChip, cowbellChip, clapsChip,
    numRecordings
};

// Our own sounds, not the original's: each drum is worked out from how the real one vibrates (its modes, its rattle, the
// blow), then stored as 8-bit companded bytes. Made once per program, on first use, so ask for one before playing.
std::span<const std::uint8_t> recording (Recording);
} // namespace omega::lmdrum
