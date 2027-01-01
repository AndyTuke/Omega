#pragma once

#include <algorithm>
#include <array>
#include <cstdint>

namespace omega::mc202
{
inline constexpr int ticksPerBeat = 48, longestStep = 239, numChannels = 2, capacity = 2600;

// One note, or a rest (a gate of nothing): how long until the next, and for how much of that it sounds. A gate as long as the
// step ties it to the next note. Times are in ticks.
struct Event
{
    enum Flag : std::uint8_t { slides = 1, accented = 2, endsBar = 4 };
    std::uint8_t pitch = 60, step = 24, gate = 12, flags = 0;
    bool is (Flag f) const noexcept { return (flags & f) != 0; }
    void set (Flag f, bool on) noexcept { flags = (std::uint8_t) (on ? flags | f : flags & ~f); }
};

// Everything the MicroComposer remembers, saved as it is: two channels share room for 2600 notes, a bar line taking a third
// of a note's. Measures are counted from 1; a bar line after the last note begins no new one.
struct Memory
{
    std::uint32_t version = 1;
    std::uint16_t counts[numChannels] = {};
    std::uint8_t cycles = 1, accentsFilter = 0, showsFlats = 0, muteMetronome = 0;
    std::array<std::array<Event, capacity>, numChannels> events {};

    int count (int channel) const noexcept { return counts[channel]; }
    Event& at (int channel, int i) noexcept { return events[(size_t) channel][(size_t) i]; }
    const Event& at (int channel, int i) const noexcept { return events[(size_t) channel][(size_t) i]; }

    int roomLeft() const noexcept // in notes
    {
        int thirds = 0;
        for (int c = 0; c < numChannels; ++c)
            for (int i = 0; i < count (c); ++i)
                thirds += at (c, i).is (Event::endsBar) ? 4 : 3;
        return std::max (0, capacity - (thirds + 2) / 3);
    }
    bool isFull() const noexcept { return count (0) + count (1) >= capacity || roomLeft() < 1; }

    bool insert (int channel, int before, const Event& e) noexcept
    {
        if (isFull())
            return false;
        auto* list = events[(size_t) channel].data();
        std::copy_backward (list + before, list + count (channel), list + count (channel) + 1);
        list[before] = e;
        ++counts[channel];
        return true;
    }
    void erase (int channel, int from, int to) noexcept
    {
        auto* list = events[(size_t) channel].data();
        std::copy (list + to, list + count (channel), list + from);
        counts[channel] = (std::uint16_t) (count (channel) - (to - from));
    }

    int measureOf (int channel, int index) const noexcept
    {
        int m = 1;
        for (int i = 0; i < std::min (index, count (channel)); ++i)
            m += at (channel, i).is (Event::endsBar) && i + 1 < count (channel) ? 1 : 0;
        return m;
    }
    int measures (int channel) const noexcept { return count (channel) == 0 ? 0 : measureOf (channel, count (channel)); }
    // The first note of a measure, and the one after its last. Past the end: the last measure's.
    int measureStart (int channel, int measure) const noexcept
    {
        int start = 0, m = 1;
        for (int i = 0; i + 1 < count (channel) && m < measure; ++i)
            if (at (channel, i).is (Event::endsBar))
            {
                start = i + 1;
                ++m;
            }
        return start;
    }
    int measureEnd (int channel, int start) const noexcept
    {
        for (int i = start; i < count (channel); ++i)
            if (at (channel, i).is (Event::endsBar))
                return i + 1;
        return count (channel);
    }
    int ticksBetween (int channel, int from, int to) const noexcept
    {
        int ticks = 0;
        for (int i = from; i < std::min (to, count (channel)); ++i)
            ticks += at (channel, i).step;
        return ticks;
    }
    int ticks (int channel) const noexcept { return ticksBetween (channel, 0, count (channel)); }

    // Something read from a file: put right what could not have been written here.
    bool repair() noexcept
    {
        if (version != 1 || counts[0] > capacity || counts[1] > capacity)
            return false;
        for (int c = 0; c < numChannels; ++c)
            for (int i = 0; i < count (c); ++i)
            {
                auto& e = at (c, i);
                e.pitch = std::min<std::uint8_t> (e.pitch, 127);
                e.step = (std::uint8_t) std::clamp<int> (e.step, 1, longestStep);
                e.gate = std::min (e.gate, e.step);
                e.flags &= 7;
            }
        return true;
    }
};

// What a new one holds: two bars of our own, a line for its own voice and a bass for whatever its second channel plays.
inline Memory startingMemory() noexcept
{
    struct Short { std::uint8_t pitch, step, gate, flags; };
    constexpr std::uint8_t s = Event::slides, a = Event::accented, bar = Event::endsBar;
    constexpr Short line[] = { { 45, 24, 12, a }, { 45, 12, 6, 0 }, { 57, 12, 12, 0 }, { 55, 24, 12, s }, { 48, 24, 18, a }, { 50, 24, 12, 0 }, { 52, 12, 12, 0 }, { 50, 12, 6, s }, { 48, 24, 12, a }, { 43, 24, 12, bar },
                               { 45, 24, 12, a }, { 45, 12, 6, 0 }, { 57, 12, 12, 0 }, { 60, 24, 12, s }, { 55, 24, 18, a }, { 52, 24, 12, 0 }, { 50, 24, 24, 0 }, { 52, 24, 12, s }, { 43, 24, 12, a | bar } };
    constexpr Short bass[] = { { 33, 96, 72, 0 }, { 31, 96, 72, bar }, { 33, 96, 72, 0 }, { 28, 96, 72, bar } };
    Memory m;
    for (const auto& e : line)
        m.events[0][m.counts[0]++] = { e.pitch, e.step, e.gate, e.flags };
    for (const auto& e : bass)
        m.events[1][m.counts[1]++] = { e.pitch, e.step, e.gate, e.flags };
    return m;
}
} // namespace omega::mc202
