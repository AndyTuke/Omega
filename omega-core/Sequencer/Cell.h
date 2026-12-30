#pragma once

#include <atomic>

namespace omega
{
// One value that any thread may read or write while the pattern plays.
template <typename T>
class Cell
{
public:
    Cell (T initially = {}) noexcept : value (initially) {}
    Cell (const Cell& other) noexcept : value (other.get()) {}
    Cell& operator= (const Cell& other) noexcept { set (other.get()); return *this; }
    Cell& operator= (T v) noexcept { set (v); return *this; }
    operator T() const noexcept { return get(); }
    T get() const noexcept { return value.load (std::memory_order_relaxed); }
    void set (T v) noexcept { value.store (v, std::memory_order_relaxed); }
    template <typename F>
    void change (F&& f) noexcept // f: T to T; another thread's change in between is not lost
    {
        T was = get();
        while (! value.compare_exchange_weak (was, f (was), std::memory_order_relaxed)) {}
    }

private:
    std::atomic<T> value;
};
} // namespace omega
