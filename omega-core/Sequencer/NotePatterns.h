#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <type_traits>

namespace omega
{
// One step of a note sequencer's pattern. The gate length is in eighths of the step (8 is a tie: the gate carries on into the
// next step without retriggering); the ratchet repeats the step 1 to 4 times.
struct NoteStep
{
    std::uint8_t note = 36;          // a MIDI note number
    std::uint8_t gateLength = 4;     // 1 to 8
    std::uint8_t ratchet = 1;        // 1 to 4
    std::uint8_t rest = 0, accent = 0, glide = 0;
};

struct NotePattern
{
    static constexpr int maxSteps = 32;
    std::array<NoteStep, maxSteps> steps {};
    std::uint8_t length = 8;         // 1 to 32: where the pattern ends (SET END)
    std::uint8_t padding[3] {};
};

// Everything such a sequencer remembers: 64 patterns in 8 banks of 8. Plain data, so it can be copied between the audio thread
// and the host's save and load, and stored in a project byte for byte: a change to it needs a new version.
struct NotePatternMemory
{
    static constexpr int banks = 8, patternsPerBank = 8, count = banks * patternsPerBank;
    static constexpr std::uint32_t currentVersion = 1;
    std::uint32_t version = currentVersion;
    std::int32_t selected = 0;       // the pattern now playing, 0 to 63
    std::array<NotePattern, count> patterns {};

    NotePattern& pattern() noexcept { return patterns[(size_t) selected]; }
    const NotePattern& pattern() const noexcept { return patterns[(size_t) selected]; }

    // Whatever a file held, only values that can be played.
    void makeSafe() noexcept
    {
        selected = std::clamp (selected, 0, count - 1);
        for (auto& p : patterns)
        {
            p.length = (std::uint8_t) std::clamp<int> (p.length, 1, NotePattern::maxSteps);
            for (auto& s : p.steps)
            {
                s.note = (std::uint8_t) std::min<int> (s.note, 127);
                s.gateLength = (std::uint8_t) std::clamp<int> (s.gateLength, 1, 8);
                s.ratchet = (std::uint8_t) std::clamp<int> (s.ratchet, 1, 4);
            }
        }
    }
};
static_assert (std::is_trivially_copyable_v<NotePatternMemory> && sizeof (NotePattern) == 196);
} // namespace omega
