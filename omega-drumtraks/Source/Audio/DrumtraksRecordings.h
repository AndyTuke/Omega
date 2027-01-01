#pragma once

#include <cstdint>
#include <span>

namespace omega::drumtraks
{
// The memory chips, one per recording and as long as the original's. The two toms are one recording, and so are the hi-hats.
enum Recording
{
    bassChip, snareChip, rimChip, tomChip, crashChip, rideChip, hatChip, clapsChip, tambourineChip, cowbellChip, cabasaChip,
    numRecordings
};

// Our own sounds, not the original's: each drum is worked out from how the real one vibrates, then stored as 8-bit companded
// bytes. Made once per program, on first use, so ask for one before playing.
std::span<const std::uint8_t> recording (Recording);
} // namespace omega::drumtraks
