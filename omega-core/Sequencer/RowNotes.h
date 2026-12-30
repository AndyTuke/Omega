#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace omega
{
inline constexpr int noteAtZeroVolts = 36; // in every one of the family's sequencers without a sound of its own

inline int noteFromVolts (float volts) noexcept { return std::clamp (noteAtZeroVolts + (int) std::lround (volts * 12.0f), 0, 127); }

// The notes of a sequencer's two rows, from what each sounds at this moment. After a step it waits a few samples: a cable
// that sends the step back to the first does so before the note is sent.
class RowNotes
{
public:
    void reset() noexcept { settle = 0; notes = { -1, -1 }; }
    void stepped() noexcept { settle = settling; }

    // Once a sample, with the note of each row or -1.
    void process (std::array<int, 2> now) noexcept
    {
        const bool strikesNow = settle > 0 && --settle == 0;
        for (std::size_t row = 0; row < notes.size() && settle == 0; ++row)
        {
            if (now[row] >= 0 && (now[row] != notes[row] || strikesNow))
                ++strikes[row];
            notes[row] = now[row];
        }
    }

    int note (int row) const noexcept { return notes[(std::size_t) row]; }          // -1 while the row is silent
    unsigned strike (int row) const noexcept { return strikes[(std::size_t) row]; } // goes up at each new one

private:
    static constexpr int settling = 4; // samples
    int settle = 0;
    std::array<int, 2> notes { -1, -1 };
    std::array<unsigned, 2> strikes {};
};
} // namespace omega
