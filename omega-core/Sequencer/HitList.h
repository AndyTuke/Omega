#pragma once

#include <algorithm>
#include <cstdint>

namespace omega
{
// The hits of many patterns, one after another in one array and each pattern's in order of time, as a drum machine with one
// memory for all keeps them. It works on the product's own array and patterns, so that a saved memory keeps its layout.
// Hit has a tick, and isSameDrum (Hit); Pattern has a count.
template <typename Hit, typename Pattern>
struct HitList
{
    Hit* hits;
    Pattern* patterns;
    int numPatterns, capacity;

    int firstHit (int p) const noexcept
    {
        int at = 0;
        for (int i = 0; i < p; ++i)
            at += patterns[i].count;
        return at;
    }
    int size() const noexcept { return firstHit (numPatterns); }

    // Writes a hit in its place, over one of the same drum at the same time, or behind the others there: the last one on a
    // channel is heard. False when it would be one more and there is no room for it.
    bool write (int p, const Hit& h, bool hasRoom) noexcept
    {
        const int first = firstHit (p), end = first + patterns[p].count, all = size();
        int at = first;
        while (at < end && hits[at].tick < h.tick)
            ++at;
        for (; at < end && hits[at].tick == h.tick; ++at)
            if (hits[at].isSameDrum (h))
            {
                hits[at] = h;
                return true;
            }
        if (! hasRoom || all >= capacity)
            return false;
        std::copy_backward (hits + at, hits + all, hits + all + 1);
        hits[at] = h;
        ++patterns[p].count;
        return true;
    }

    // Takes hits out of a pattern: those which() says yes to.
    template <typename Which>
    bool remove (int p, Which&& which) noexcept
    {
        Hit *begin = hits + firstHit (p), *end = begin + patterns[p].count, *last = hits + size();
        Hit* kept = std::remove_if (begin, end, which);
        if (kept == end)
            return false;
        std::copy (end, last, kept);
        patterns[p].count = (decltype (patterns[p].count)) (patterns[p].count - (end - kept));
        return true;
    }

    // The hits of one pattern behind those of another, or of itself, so many ticks later. The caller has seen that they fit.
    void append (int from, int to, std::uint32_t later) noexcept
    {
        const int added = patterns[from].count, all = size();
        Hit* const at = hits + firstHit (to) + patterns[to].count;
        std::copy_backward (at, hits + all, hits + all + added);
        const int first = firstHit (from) + (from > to ? added : 0); // the source may have moved up with the rest
        for (int i = 0; i < added; ++i)
        {
            at[i] = hits[first + i];
            at[i].tick += later;
        }
        patterns[to].count = (decltype (patterns[to].count)) (patterns[to].count + added);
    }
};
} // namespace omega
