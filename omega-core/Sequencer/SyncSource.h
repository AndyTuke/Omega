#pragma once

#include <array>

namespace omega
{
// Where a rhythm box's steps come from: its panel's SYNC setting. MIDI and USB are the two ways into the original; here both
// are the host, or a MIDI clock. A cable in SYNC IN is always listened to.
enum SyncSource { syncInternal, syncMidi, syncUsb, syncTrigger, numSyncSources };

// Pulses to the quarter note on SYNC IN, by choice; 0 is a pulse a step.
inline constexpr std::array<int, 4> syncRates { 0, 2, 24, 48 };
} // namespace omega
