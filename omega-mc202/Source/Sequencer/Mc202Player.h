#pragma once

#include "Sequencer/Mc202Memory.h"

#include <array>
#include <cstdint>

namespace omega::mc202
{
// Plays the two channels side by side, one tick at a time. They begin together, and with CYCLE on they begin again together
// once the longer has ended.
class Mc202Player
{
public:
    struct Channel
    {
        int next = 0, now = -1, left = 0, gateLeft = 0, measure = 1;
        int pitch = 60;
        bool ended = false, gate = false, slides = false, accented = false;
    };

    void rewind() noexcept { place = {}; finished = false; waits = 0; }
    void closeGates() noexcept { for (auto& c : place) c.gate = false; }
    bool hasFinished() const noexcept { return finished; }
    const Channel& channel (int c) const noexcept { return place[(size_t) c]; }

    void tick (const Memory& m, int muted = -1) noexcept
    {
        if (finished)
            return;
        if (waits > 0)
        {
            --waits;
            return;
        }
        beginDue (m);
        if (place[0].ended && place[1].ended)
        {
            rewind();
            if (m.cycles != 0)
                beginDue (m);
            if (m.cycles == 0 || (place[0].ended && place[1].ended))
            {
                finished = true;
                closeGates();
                return;
            }
        }
        for (int c = 0; c < numChannels; ++c)
        {
            auto& p = place[(size_t) c];
            p.gate = ! p.ended && p.gateLeft > 0 && c != muted;
            p.left = std::max (0, p.left - 1);
            p.gateLeft = std::max (0, p.gateLeft - 1);
        }
    }

    // As if this many ticks had been played since the beginning.
    void placeAt (const Memory& m, std::int64_t ticks) noexcept
    {
        rewind();
        const int whole = std::max (m.ticks (0), m.ticks (1));
        if (ticks < 0 || whole == 0)
        {
            waits = std::max<std::int64_t> (0, -ticks);
            return;
        }
        if (ticks >= whole && m.cycles == 0)
        {
            finished = true;
            return;
        }
        for (int c = 0; c < numChannels; ++c)
        {
            auto& p = place[(size_t) c];
            int from = (int) (ticks % whole);
            while (p.next < m.count (c) && from >= m.at (c, p.next).step)
            {
                from -= m.at (c, p.next).step;
                begin (m, c);
                p.left = 0;
            }
            if (from > 0 && p.next < m.count (c)) // in the middle of a note
            {
                begin (m, c);
                p.left -= from;
                p.gateLeft = std::max (0, p.gateLeft - from);
            }
        }
    }

private:
    void beginDue (const Memory& m) noexcept
    {
        for (int c = 0; c < numChannels; ++c)
            if (auto& p = place[(size_t) c]; ! p.ended && p.left <= 0)
                begin (m, c);
    }
    void begin (const Memory& m, int c) noexcept
    {
        auto& p = place[(size_t) c];
        if (p.next >= m.count (c))
        {
            p.ended = true;
            p.gateLeft = 0;
            return;
        }
        if (p.next > 0 && m.at (c, p.next - 1).is (Event::endsBar))
            ++p.measure;
        const auto& e = m.at (c, p.now = p.next++);
        p.left = std::max<int> (e.step, 1);
        p.gateLeft = std::min<int> (e.gate, p.left);
        if (p.gateLeft > 0) // a rest leaves the pitch where it was
        {
            p.pitch = e.pitch;
            p.slides = e.is (Event::slides);
            p.accented = e.is (Event::accented);
        }
    }

    std::array<Channel, numChannels> place {};
    bool finished = false;
    std::int64_t waits = 0; // ticks until the song begins
};
} // namespace omega::mc202
