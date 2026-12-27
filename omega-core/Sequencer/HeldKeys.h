#pragma once

#include <algorithm>
#include <array>
#include <cstdint>

namespace omega
{
// The keys held down, in the order they went down.
class HeldKeys
{
public:
    void press (int note) noexcept
    {
        release (note);
        if (count < (int) notes.size())
            notes[(size_t) count++] = (std::uint8_t) note;
    }
    void release (int note) noexcept
    {
        const auto end = std::remove (notes.begin(), notes.begin() + count, (std::uint8_t) note);
        count = (int) (end - notes.begin());
    }
    void clear() noexcept { count = 0; }
    int size() const noexcept { return count; }
    bool has (int note) const noexcept { return std::find (notes.begin(), notes.begin() + count, (std::uint8_t) note) != notes.begin() + count; }
    int at (int index) const noexcept { return notes[(size_t) index]; } // 0 went down first
    int last() const noexcept { return count > 0 ? notes[(size_t) count - 1] : -1; }
    int lowest() const noexcept { return count > 0 ? *std::min_element (notes.begin(), notes.begin() + count) : -1; }
    int highest() const noexcept { return count > 0 ? *std::max_element (notes.begin(), notes.begin() + count) : -1; }
    // The next one up from a note, or down; -1 when there is none.
    int above (int note) const noexcept
    {
        int best = -1;
        for (int i = 0; i < count; ++i)
            if (notes[(size_t) i] > note && (best < 0 || notes[(size_t) i] < best))
                best = notes[(size_t) i];
        return best;
    }
    int below (int note) const noexcept
    {
        int best = -1;
        for (int i = 0; i < count; ++i)
            if (notes[(size_t) i] < note && notes[(size_t) i] > best)
                best = notes[(size_t) i];
        return best;
    }

private:
    std::array<std::uint8_t, 128> notes {};
    int count = 0;
};
} // namespace omega
