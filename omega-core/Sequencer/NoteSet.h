#pragma once

#include <algorithm>
#include <cstdint>

namespace omega
{
// Up to eight notes (none is 0, note n is n + 1), kept close together at the low end.
struct NoteSet
{
    static int at (std::uint64_t w, int i) noexcept { return (int) ((w >> (8 * i)) & 0xff) - 1; }
    static int count (std::uint64_t w) noexcept { int n = 0; while (n < 8 && at (w, n) >= 0) ++n; return n; }
    static bool has (std::uint64_t w, int note) noexcept { for (int i = 0; i < 8; ++i) if (at (w, i) == note) return true; return false; }
    static std::uint64_t only (int note) noexcept { return (std::uint64_t) (std::clamp (note, 0, 127) + 1); }
    static std::uint64_t without (std::uint64_t w, int note) noexcept
    {
        std::uint64_t out = 0;
        for (int i = 0, n = 0; i < 8; ++i)
            if (const int v = at (w, i); v >= 0 && v != note)
                out |= only (v) << (8 * n++);
        return out;
    }
    static std::uint64_t with (std::uint64_t w, int note, int most) noexcept // past the most, the first one goes
    {
        w = without (w, note);
        while (count (w) >= most)
            w = without (w, at (w, 0));
        return w | only (note) << (8 * count (w));
    }
    template <typename F>
    static std::uint64_t each (std::uint64_t w, F&& moved) noexcept
    {
        std::uint64_t out = 0;
        for (int i = 0; i < 8 && at (w, i) >= 0; ++i)
            out = with (out, moved (at (w, i)), 8);
        return out;
    }
    static std::uint64_t checked (std::uint64_t w) noexcept { return each (w, [] (int n) { return std::min (n, 127); }); }
};
} // namespace omega
