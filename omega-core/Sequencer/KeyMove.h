#pragma once

#include <cstdint>

namespace omega
{
// A key of the window going down or up, for an ActionQueue. together: pressed with another key at once, which a mouse does
// with its right button; which key that is, the product says. velocity: how hard, for keys that know, up to 127.
struct KeyMove
{
    std::uint8_t key = 0;
    bool down = false, together = false;
    std::uint8_t velocity = 127;
    bool needsEnd() const noexcept { return down; }
};
} // namespace omega
