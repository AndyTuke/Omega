#pragma once

#include "Sequencer/Mc202Memory.h"

#include <array>

namespace omega::mc202
{
// Writes what is played as it is played: two bars to count in, then every key's step and gate as they come. A note or a
// silence that crosses a bar, or is longer than a step can be, is written as several, tied; bar lines come by themselves.
// Tapping writes the rhythm of the taps to pitches that are already there.
class Mc202Recorder
{
public:
    enum class Kind { playing, tapping };
    enum class Beat { none, first, other };

    void start (Kind k, int beatsInBar) noexcept
    {
        kind = k;
        bar = std::clamp (beatsInBar, 1, 9) * ticksPerBeat;
        at = -2 * bar;
        running = true;
    }
    bool isRunning() const noexcept { return running; }
    bool isCountingIn() const noexcept { return running && at < 0; }
    Kind what() const noexcept { return kind; }
    int barNow() const noexcept { return at < 0 ? (at + 2 * bar) / bar + 1 : at / bar + 1; }

    // The next tick's beat, before the tick is played: what the metronome sounds.
    Beat beat() const noexcept
    {
        const int t = at + 2 * bar;
        return t % bar == 0 ? Beat::first : t % ticksPerBeat == 0 ? Beat::other : Beat::none;
    }

    // One tick. from: where the writing starts; held: the key down, or -1.
    void tick (Memory& m, int channel, int from, int held) noexcept
    {
        if (at++ != -1)
        {
            if (at > 0 && (at % bar == 0 || at - begun >= longestStep))
                close (m, channel, at % bar == 0);
            return;
        }
        // The first bar begins: what was there goes, but for the pitches a tapped rhythm is for.
        waiting = taken = 0;
        if (kind == Kind::tapping)
            for (int i = from; i < m.count (channel); ++i)
                kept[(size_t) waiting++] = m.at (channel, i);
        m.erase (channel, from, m.count (channel));
        begun = 0;
        sounding = false;
        now = {};
        now.gate = 0;
        if (held >= 0)
            press (m, channel, held);
    }

    // A key, or a tap, whose own pitch comes from what is there. Gives the pitch that sounds, or -1.
    int press (Memory& m, int channel, int pitch) noexcept
    {
        if (! running || at < 0)
            return pitch;
        close (m, channel, false);
        now.flags = 0;
        if (kind == Kind::tapping)
        {
            if (taken >= waiting)
                return -1;
            now = kept[(size_t) taken++];
            now.set (Event::endsBar, false);
        }
        else
            now.pitch = (std::uint8_t) pitch;
        sounding = isNote = true;
        return now.pitch;
    }
    void release() noexcept
    {
        if (sounding)
            closedAt = at;
        sounding = false;
    }

    // Fills the last bar with silence, and gives back the pitches no tap came for.
    void stop (Memory& m, int channel) noexcept
    {
        if (! running)
            return;
        if (at > 0)
        {
            release();
            while (at % bar != 0 || at != begun)
            {
                const int end = std::min (at % bar == 0 ? at : at + bar - at % bar, begun + longestStep);
                at = end;
                close (m, channel, at % bar == 0);
            }
        }
        if (at >= 0 && kind == Kind::tapping)
            while (taken < waiting)
                m.insert (channel, m.count (channel), kept[(size_t) taken++]);
        running = false;
    }

private:
    // What has lasted until now becomes a note, or a rest; a key still down goes on into the next.
    void close (Memory& m, int channel, bool atBar) noexcept
    {
        const int length = at - begun;
        if (length > 0)
        {
            now.step = (std::uint8_t) length;
            now.gate = (std::uint8_t) (sounding ? length : isNote ? std::clamp (closedAt - begun, 1, length) : 0);
            now.set (Event::endsBar, atBar);
            m.insert (channel, m.count (channel), now);
            now.flags = 0;
            isNote = sounding;
        }
        begun = at;
    }

    Kind kind = Kind::playing;
    int bar = 4 * ticksPerBeat, at = 0, begun = 0, closedAt = 0, waiting = 0, taken = 0;
    bool running = false, sounding = false, isNote = false;
    Event now {};
    std::array<Event, capacity> kept {};
};
} // namespace omega::mc202
