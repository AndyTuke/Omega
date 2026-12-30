#pragma once

#include <algorithm>
#include <array>

namespace omega::oxione
{
struct ScaleInfo { const char* name; unsigned notes; }; // bit n: n semitones above the root belongs to it

constexpr unsigned scaleOf (std::initializer_list<int> semitones)
{
    unsigned mask = 0;
    for (int s : semitones)
        mask |= 1u << s;
    return mask;
}

inline constexpr std::array scales
{
    ScaleInfo { "CHROMATIC", 0xfff },
    ScaleInfo { "MAJOR",     scaleOf ({ 0, 2, 4, 5, 7, 9, 11 }) },
    ScaleInfo { "MINOR",     scaleOf ({ 0, 2, 3, 5, 7, 8, 10 }) },
    ScaleInfo { "DORIAN",    scaleOf ({ 0, 2, 3, 5, 7, 9, 10 }) },
    ScaleInfo { "PHRYGIAN",  scaleOf ({ 0, 1, 3, 5, 7, 8, 10 }) },
    ScaleInfo { "LYDIAN",    scaleOf ({ 0, 2, 4, 6, 7, 9, 11 }) },
    ScaleInfo { "MIXOLYDIAN", scaleOf ({ 0, 2, 4, 5, 7, 9, 10 }) },
    ScaleInfo { "LOCRIAN",   scaleOf ({ 0, 1, 3, 5, 6, 8, 10 }) },
    ScaleInfo { "PENTAMAJ",  scaleOf ({ 0, 2, 4, 7, 9 }) },
    ScaleInfo { "PENTAMIN",  scaleOf ({ 0, 3, 5, 7, 10 }) },
    ScaleInfo { "HARM MIN",  scaleOf ({ 0, 2, 3, 5, 7, 8, 11 }) },
    ScaleInfo { "MELODIC",   scaleOf ({ 0, 2, 3, 5, 7, 9, 11 }) },
    ScaleInfo { "BLUES",     scaleOf ({ 0, 3, 5, 6, 7, 10 }) },
    ScaleInfo { "ARABIAN",   scaleOf ({ 0, 2, 4, 5, 6, 8, 10 }) },
    ScaleInfo { "ROMANIAN",  scaleOf ({ 0, 2, 3, 6, 7, 9, 10 }) },
    ScaleInfo { "BALINESE",  scaleOf ({ 0, 1, 3, 7, 8 }) },
    ScaleInfo { "HUNGAR 1",  scaleOf ({ 0, 2, 3, 6, 7, 8, 11 }) },
    ScaleInfo { "HUNGAR 2",  scaleOf ({ 0, 3, 4, 6, 7, 9, 10 }) },
    ScaleInfo { "ORIENTAL",  scaleOf ({ 0, 1, 4, 5, 6, 9, 10 }) },
    ScaleInfo { "RAGA TODI", scaleOf ({ 0, 1, 3, 6, 7, 8, 11 }) },
    ScaleInfo { "CHINESE",   scaleOf ({ 0, 4, 6, 7, 11 }) },
    ScaleInfo { "JAPAN 1",   scaleOf ({ 0, 2, 3, 7, 8 }) },
    ScaleInfo { "JAPAN 2",   scaleOf ({ 0, 1, 5, 7, 8 }) },
    ScaleInfo { "PERSIAN",   scaleOf ({ 0, 1, 4, 5, 6, 8, 11 }) },
    ScaleInfo { "DIMINISH",  scaleOf ({ 0, 2, 3, 5, 6, 8, 9, 11 }) },
    ScaleInfo { "PHRYGDOM",  scaleOf ({ 0, 1, 4, 5, 7, 8, 10 }) },
    ScaleInfo { "BYZANTINE", scaleOf ({ 0, 1, 4, 5, 7, 8, 11 }) },
    ScaleInfo { "SPAIN PHRY", scaleOf ({ 0, 1, 3, 4, 5, 7, 8, 10 }) },
    ScaleInfo { "NEAPOL MIN", scaleOf ({ 0, 1, 3, 5, 7, 8, 11 }) },
    ScaleInfo { "NEAPOL MAJ", scaleOf ({ 0, 1, 3, 5, 7, 9, 11 }) },
    ScaleInfo { "UKRAINIAN", scaleOf ({ 0, 2, 3, 6, 7, 9, 10 }) },
};
inline constexpr int numScales = (int) scales.size();

// A scale on a root. Its degrees run on through the octaves; degree 0 is the root in the lowest octave, note 0 to 11.
class ScaleOnRoot
{
public:
    ScaleOnRoot (int scale, int root) noexcept : base (root % 12)
    {
        const auto mask = scales[(size_t) std::clamp (scale, 0, numScales - 1)].notes;
        for (int s = 0; s < 12; ++s)
            if (mask & (1u << s))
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
} // namespace omega::oxione
