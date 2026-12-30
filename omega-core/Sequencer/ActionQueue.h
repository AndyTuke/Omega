#pragma once

#include <array>
#include <atomic>

namespace omega
{
// What a window asks of the audio thread, in order: one writer, one reader. When it is nearly full, a key pressed is turned
// away (Action::needsEnd), so that there is always room for the end of one that sounds.
template <typename Action>
class ActionQueue
{
public:
    void push (const Action& a) noexcept
    {
        const auto in = head.load (std::memory_order_relaxed);
        const auto held = in - tail.load (std::memory_order_acquire);
        if (held >= size || (a.needsEnd() && held >= size * 3 / 4)) // room is kept for the notes' ends
            return;
        items[in % size] = a;
        head.store (in + 1, std::memory_order_release);
    }
    bool pop (Action& a) noexcept
    {
        const auto out = tail.load (std::memory_order_relaxed);
        if (out == head.load (std::memory_order_acquire))
            return false;
        a = items[out % size];
        tail.store (out + 1, std::memory_order_release);
        return true;
    }

private:
    static constexpr unsigned size = 256;
    std::array<Action, size> items {};
    std::atomic<unsigned> head { 0 }, tail { 0 };
};
} // namespace omega
