#pragma once

#include "Sequencer/OxiOneGenerators.h"

#include <algorithm>
#include <array>

namespace omega::oxione
{
// Held notes and the notes of chords, played one after another.
struct Arpeggio
{
    enum Type { off, up, down, upDown, twice, zigzagDown, zigzagUp, inwards, pinky, thumb, random, shuffled, asPlayed, numTypes };
    static constexpr const char* names[numTypes] = { "Off", "Up", "Down", "UpDn", "2Up2D", "AltIn", "AltOu", "AltIO", "Pinky", "Thumb", "Rand", "Rand1", "Order" };
    static constexpr int most = 8 * 8;

    // The n-th note of it: of up to eight notes, over so many octaves more, up or down.
    static int note (int type, std::uint64_t notes, int octaves, int n, int voiceLuck) noexcept
    {
        std::array<int, most> all {};
        const int own = Notes::count (notes);
        if (own == 0)
            return -1;
        int size = 0;
        std::array<int, 8> first {};
        for (int i = 0; i < own; ++i)
            first[(size_t) i] = Notes::at (notes, i);
        if (type != asPlayed)
            std::sort (first.begin(), first.begin() + own);
        for (int o = std::min (octaves, 0); o <= std::max (octaves, 0); ++o)
            for (int i = 0; i < own; ++i)
                all[(size_t) size++] = first[(size_t) i] + 12 * o;
        return std::clamp (all[(size_t) place (type, n, size, voiceLuck)], 0, 127);
    }

private:
    // Which of size notes, the lowest first, comes n-th.
    static int place (int type, int n, int size, int voiceLuck) noexcept
    {
        const int top = size - 1, i = n % size;
        const auto thereAndBack = [size] (int k) { if (size < 2) return 0; k %= 2 * size - 2; return k < size ? k : 2 * size - 2 - k; };
        const auto zigzag = [size] (int k) // 0 2 1 3 2 4 ...
        {
            if (size < 3)
                return k % size;
            const int round = 2 * (size - 2), at = k % round;
            return at / 2 + (at & 1) * 2;
        };
        const auto against = [size] (int k) { const int others = std::max (1, size - 1); return (k / 2) % others; };
        switch (type)
        {
            case down:       return top - i;
            case upDown:     return thereAndBack (n);
            case twice:      return thereAndBack (n / 2);
            case zigzagDown: return top - zigzag (n);
            case zigzagUp:   return zigzag (n);
            case inwards:    return i & 1 ? i / 2 : top - i / 2;
            case pinky:      return n & 1 ? top : std::min (against (n), top);
            case thumb:      return n & 1 ? std::min (against (n) + 1, top) : 0;
            case random:     return std::min (top, (int) (luck (n, voiceLuck, 71) * (float) size));
            case shuffled:
            {
                std::array<int, most> order {};
                for (int k = 0; k < size; ++k)
                    order[(size_t) k] = k;
                for (int k = top; k > 0; --k)
                    std::swap (order[(size_t) k], order[(size_t) std::min (k, (int) (luck (k, voiceLuck, 72) * (float) (k + 1)))]);
                return order[(size_t) i];
            }
            default: return i;
        }
    }
};

// Which of an arpeggio's ticks sound: pulses spread over a length, each with so many right after it.
inline bool arpSounds (const Arp& a, std::int64_t tick) noexcept
{
    const int length = std::clamp<int> (a.length, 1, 32), at = (int) (tick % length);
    for (int r = 0; r <= std::min<int> (a.repeats, 16); ++r)
        if (euclid (at + length - r % length, length, a.pulses, a.turned))
            return true;
    return false;
}

// The roller's rates: down the keyboard's thirteenth column.
struct RollRate { const char* name; double beats; };
inline constexpr std::array rollRates { RollRate { "1/32", 0.125 }, RollRate { "1/32d", 0.1875 }, RollRate { "1/16", 0.25 }, RollRate { "1/16d", 0.375 },
                                        RollRate { "1/8", 0.5 },    RollRate { "1/8d", 0.75 },    RollRate { "1/4", 1.0 },   RollRate { "1/4d", 1.5 } };
} // namespace omega::oxione
