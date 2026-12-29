#pragma once

#include <Sequencer/HeldKeys.h>
#include <Sequencer/Random.h>

#include <algorithm>

namespace omega
{
// Plays held keys one by one, over one octave or more. It keeps only its place, so the keys may change as it goes.
class Arpeggiator
{
public:
    enum class Order { up, down, upDown, downUp, random };

    void restart() noexcept { at = -1; }

    // The next note, or -1 with no key held. Octaves is how many it covers; below is how many of them lie under the keys.
    int next (const HeldKeys& keys, Order order, int octaves, int below = 0, Random* random = nullptr) noexcept
    {
        const int keyCount = keys.size(), length = keyCount * octaves;
        if (length == 0)
            return -1;
        if (order == Order::random && random != nullptr)
            at = std::min (length - 1, (int) (random->nextUnit() * (float) length));
        else if (at < 0 || at >= length)
        {
            upwards = order == Order::up || order == Order::upDown;
            at = upwards ? 0 : length - 1;
        }
        else if (order == Order::upDown || order == Order::downUp)
        {
            if (length == 1)
                at = 0;
            else
            {
                if (upwards ? at == length - 1 : at == 0)
                    upwards = ! upwards;
                at += upwards ? 1 : -1;
            }
        }
        else
        {
            upwards = order == Order::up;
            at = (at + (upwards ? 1 : length - 1)) % length;
        }
        int note = keys.lowest();
        for (int i = at % keyCount; i > 0; --i)
            note = keys.above (note);
        return std::clamp (note + 12 * (at / keyCount - below), 0, 127);
    }

private:
    int at = -1;
    bool upwards = true;
};
} // namespace omega
