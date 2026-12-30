#pragma once

#include <array>
#include <cstddef>

namespace omega
{
// A scale on a root, given as the bits of ScaleInfo (Quantizer.h). Its degrees run on through the octaves;
// degree 0 is the root in the lowest octave, note 0 to 11.
class ScaleOnRoot
{
public:
    ScaleOnRoot (unsigned noteMask, int root) noexcept : base (root % 12)
    {
        for (int s = 0; s < 12; ++s)
            if (noteMask & (1u << s))
                steps[(size_t) size++] = s;
    }
    int degrees() const noexcept { return size; } // in an octave
    int note (int degree) const noexcept
    {
        const int octave = floorDiv (degree, size);
        return base + octave * 12 + steps[(size_t) (degree - octave * size)];
    }
    // The degree at or just below a note.
    int degree (int n) const noexcept
    {
        const int octave = floorDiv (n - base, 12), within = n - base - octave * 12;
        int d = 0;
        while (d + 1 < size && steps[(size_t) d + 1] <= within)
            ++d;
        return octave * size + d;
    }
    bool has (int n) const noexcept { return note (degree (n)) == n; }
    int snapped (int n) const noexcept
    {
        const int below = note (degree (n)), above = note (degree (n) + 1);
        return n - below <= above - n ? below : above;
    }
    int moved (int n, int by) const noexcept { return by == 0 ? n : note (degree (n) + by) + (n - note (degree (n))); }

private:
    static int floorDiv (int a, int b) noexcept { return a >= 0 ? a / b : -((-a + b - 1) / b); }
    std::array<int, 12> steps {};
    int size = 0, base = 0;
};
} // namespace omega
