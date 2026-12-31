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
