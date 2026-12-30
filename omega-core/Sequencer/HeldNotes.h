#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace omega
{
// How many lines hold each note of each MIDI channel. A note that two of them play is struck again for the second, and ends
// only when both have let it go.
class HeldNotes
{
public:
    void reset() noexcept { *this = {}; }
    // send: (note is on). channel 0 to 15.
    template <typename F> void start (int channel, int note, F&& send)
    {
        auto& held = holders[(size_t) (channel & 15)][(size_t) (note & 127)];
        if (held > 0)
            send (false);
        ++held;
        send (true);
    }
    template <typename F> void end (int channel, int note, F&& send)
    {
        auto& held = holders[(size_t) (channel & 15)][(size_t) (note & 127)];
        if (held > 0 && --held == 0)
            send (false);
    }

private:
    std::array<std::array<std::uint8_t, 128>, 16> holders {};
};
} // namespace omega
