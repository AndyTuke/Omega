#pragma once

#include <cstdint>
#include <span>

namespace omega::volcasample
{
// The hundred sounds it comes with: our own, made in code (omega-core/Audio/StruckSound.h), 16 bits at the machine's rate. Each is
// made when it is first asked for and kept for the rest of the program: call this off the audio thread.
std::span<const std::int16_t> recording (int place);
const char* recordingName (int place) noexcept; // any thread
} // namespace omega::volcasample
