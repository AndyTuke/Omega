#pragma once

#include <atomic>
#include <cmath>

namespace omega
{
// The largest left and right peak since a meter last looked: the audio thread raises it, one reader takes it, so a short
// peak between two pictures of the meter still shows. From mu-core's MeterHold.h (mu 74f40827).
class PeakHold
{
public:
    void raise (float left, float right) noexcept
    {
        if (left > l.load (std::memory_order_relaxed))
            l.store (left, std::memory_order_relaxed);
        if (right > r.load (std::memory_order_relaxed))
            r.store (right, std::memory_order_relaxed);
    }

    float takeLeft() noexcept { return l.exchange (0.0f, std::memory_order_relaxed); }
    float takeRight() noexcept { return r.exchange (0.0f, std::memory_order_relaxed); }

private:
    std::atomic<float> l { 0.0f }, r { 0.0f };
};
} // namespace omega
