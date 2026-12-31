#pragma once

#include <Sequencer/DrumSequencer.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <utility>

namespace omega
{
// The songs a drum machine keeps (its panel may call them tracks): each a list of patterns, a bar apiece, with at most one bar
// marked to go back to. The window edits them while the audio thread reads them; each bar is one atomic byte, so there is
// nothing to lock.
class DrumSongs
{
public:
    static constexpr int maxSongs = 16, maxBars = 250;
    static_assert (maxBars <= DrumSequencer::maxSongParts);

    int length (int song) const noexcept { return at (song).length.load (std::memory_order_acquire); }
    int pattern (int song, int bar) const noexcept { return inside (song, bar) ? at (song).bars[(size_t) bar].load (std::memory_order_relaxed) : -1; }
    int sign (int song) const noexcept { const int s = at (song).sign.load (std::memory_order_relaxed); return s < length (song) ? s : -1; } // -1: none
    std::uint32_t changes() const noexcept { return edits.load (std::memory_order_acquire); }

    // The bar after the last makes the song longer.
    void setBar (int song, int bar, int patternIndex) noexcept
    {
        if (bar < 0 || bar > length (song) || bar >= maxBars)
            return;
        at (song).bars[(size_t) bar].store ((std::uint8_t) std::clamp (patternIndex, 0, DrumSequencer::numPatterns - 1), std::memory_order_relaxed);
        if (bar == length (song))
            at (song).length.store (bar + 1, std::memory_order_release);
        changed();
    }
    void insertBar (int song, int bar, int patternIndex) noexcept
    {
        const int before = length (song);
        if (bar < 0 || bar > before || before >= maxBars)
            return;
        for (int i = before; i > bar; --i)
            at (song).bars[(size_t) i].store (at (song).bars[(size_t) (i - 1)].load (std::memory_order_relaxed), std::memory_order_relaxed);
        at (song).length.store (before + 1, std::memory_order_release);
        setBar (song, bar, patternIndex);
    }
    void removeBar (int song, int bar) noexcept
    {
        if (! inside (song, bar))
            return;
        for (int i = bar; i + 1 < length (song); ++i)
            at (song).bars[(size_t) i].store (at (song).bars[(size_t) (i + 1)].load (std::memory_order_relaxed), std::memory_order_relaxed);
        setLength (song, length (song) - 1);
    }
    void setLength (int song, int bars) noexcept // shorter only
    {
        at (song).length.store (std::clamp (bars, 0, length (song)), std::memory_order_release);
        changed();
    }
    void setSign (int song, int bar) noexcept
    {
        at (song).sign.store (inside (song, bar) ? bar : -1, std::memory_order_relaxed);
        changed();
    }

    void copy (int from, int to) noexcept
    {
        if (from == to)
            return;
        setLength (to, 0);
        for (int i = 0; i < length (from); ++i)
            setBar (to, i, pattern (from, i));
        setSign (to, sign (from));
    }

    // ---- The same song as a machine that counts repeats shows it: parts, each one pattern so many bars running.
    struct Part { int first = 0, times = 0, pattern = -1; };
    int numParts (int song) const noexcept { return length (song) == 0 ? 0 : partOfBar (song, length (song) - 1) + 1; }
    int partOfBar (int song, int bar) const noexcept
    {
        int part = 0;
        for (int i = 1; i <= std::min (bar, length (song) - 1); ++i)
            part += pattern (song, i) != pattern (song, i - 1) ? 1 : 0;
        return part;
    }
    Part part (int song, int which) const noexcept // times 0: there is no such part
    {
        Part p;
        for (int i = 0, at = 0; i < length (song); ++i)
        {
            at += i > 0 && pattern (song, i) != pattern (song, i - 1) ? 1 : 0;
            if (at == which && p.times++ == 0)
                p.first = i, p.pattern = pattern (song, i);
        }
        return p;
    }
    // After this part, or as the first. Returns which part it is now: the same pattern again only makes the part longer.
    int addPart (int song, int after, int patternIndex) noexcept
    {
        const auto before = part (song, after);
        const int bar = std::min (before.first + before.times, maxBars - 1);
        insertBar (song, bar, patternIndex);
        return partOfBar (song, bar);
    }
    void setTimes (int song, int which, int times) noexcept
    {
        const auto p = part (song, which);
        if (p.times == 0)
            return;
        for (int i = p.times; i < times; ++i)
            insertBar (song, p.first, p.pattern);
        for (int i = std::max (1, times); i < p.times; ++i)
            removeBar (song, p.first);
    }
    void setPartPattern (int song, int which, int patternIndex) noexcept
    {
        const auto p = part (song, which);
        for (int i = 0; i < p.times; ++i)
            setBar (song, p.first + i, patternIndex);
    }
    void removePart (int song, int which) noexcept
    {
        const auto p = part (song, which);
        for (int i = 0; i < p.times; ++i)
            removeBar (song, p.first);
    }

    // Audio thread, once a block: this song plays, or none. Does something only when what plays has changed.
    void play (DrumSequencer& sequencer, int song, int firstBar) noexcept
    {
        const auto now = changes();
        sequencer.setSongStart (firstBar);
        if (song == loaded && (song < 0 || now == loadedChanges))
            return;
        loaded = song;
        loadedChanges = now;
        std::array<int, maxBars> order;
        const int bars = song < 0 ? 0 : length (song);
        for (int i = 0; i < bars; ++i)
            order[(size_t) i] = at (song).bars[(size_t) i].load (std::memory_order_relaxed);
        sequencer.setSong ({ order.data(), (size_t) bars });
    }

private:
    struct Song
    {
        std::array<std::atomic<std::uint8_t>, maxBars> bars {};
        std::atomic<int> length { 0 }, sign { -1 };
    };
    Song& at (int song) noexcept { return songs[(size_t) std::clamp (song, 0, maxSongs - 1)]; }
    const Song& at (int song) const noexcept { return songs[(size_t) std::clamp (song, 0, maxSongs - 1)]; }
    bool inside (int song, int bar) const noexcept { return bar >= 0 && bar < length (song); }
    void changed() noexcept { edits.fetch_add (1, std::memory_order_release); }

    std::array<Song, maxSongs> songs {};
    std::atomic<std::uint32_t> edits { 0 };
    int loaded = -1;
    std::uint32_t loadedChanges = 0;
};

// Writing a song bar by bar with one key, WRITE / NEXT: it puts the chosen pattern in the bar and goes on. After a bar put on
// the end comes the next new one; after the last of those there were comes the first. So going round a song without choosing
// another pattern changes nothing. Window only.
class DrumSongWriter
{
public:
    int bar() const noexcept { return at; }
    bool isEnding() const noexcept { return ending; }
    void endWithNext() noexcept { ending = true; } // the next bar written is the last

    // To a bar, or to the place after the last one, where the song goes on.
    void goTo (const DrumSongs& songs, int song, int wanted) noexcept
    {
        at = std::clamp (wanted, 0, std::min (songs.length (song), DrumSongs::maxBars - 1));
        ending = false;
    }
    // True when the song has changed.
    bool write (DrumSongs& songs, int song, int chosenPattern) noexcept
    {
        const int before = songs.length (song);
        const bool ends = std::exchange (ending, false);
        at = std::min (at, before);
        const bool isSame = songs.pattern (song, at) == chosenPattern && ! ends;
        if (! isSame)
            songs.setBar (song, at, chosenPattern);
        if (ends)
            songs.setLength (song, at + 1);
        ++at;
        if (ends || at == before || at >= DrumSongs::maxBars)
            at = 0;
        return ! isSame;
    }

private:
    int at = 0;
    bool ending = false;
};
} // namespace omega
