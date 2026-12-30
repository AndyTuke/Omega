#pragma once

#include <atomic>
#include <cstddef>
#include <memory>
#include <vector>

namespace omega
{
// Patterns that are edited in place while they play, and swapped whole when one is loaded, pasted, cleared or taken back.
// Each place holds the one being played. A new one is made off the audio thread, which takes it when its moment has come
// and hands the old one back to be freed. The audio thread never waits, copies or frees; the writers must share a lock.
template <typename Pattern>
class PatternShelf
{
public:
    explicit PatternShelf (std::size_t numPlaces)
    {
        for (std::size_t i = 0; i < numPlaces; ++i)
        {
            places.push_back (std::make_unique<Place>());
            places.back()->playing = places.back()->newest = new Pattern();
        }
    }
    ~PatternShelf()
    {
        for (auto& p : places)
        {
            delete p->playing;
            delete p->coming.load();
            delete p->done.load();
        }
    }
    PatternShelf (const PatternShelf&) = delete;
    PatternShelf& operator= (const PatternShelf&) = delete;

    // ---- Writers, under their lock. The one to show and edit: the last that was put here at once, or has been launched.
    Pattern& edited (std::size_t place)
    {
        auto& p = *places[place];
        tidy (p);
        if (p.waiting != nullptr && p.coming.load (std::memory_order_acquire) == nullptr)
        {
            p.newest = p.waiting; // its moment came
            p.waiting = nullptr;
        }
        return *p.newest;
    }
    const Pattern& edited (std::size_t place) const { return const_cast<PatternShelf*> (this)->edited (place); }

    void put (std::size_t place, std::unique_ptr<Pattern> fresh) { offer (place, std::move (fresh), true); }     // at the next block
    void launch (std::size_t place, std::unique_ptr<Pattern> fresh) { offer (place, std::move (fresh), false); } // when the player says so
    bool isWaiting (std::size_t place) { edited (place); return places[place]->waiting != nullptr; }

    // ---- Audio thread
    const Pattern& playing (std::size_t place) const noexcept { return *places[place]->playing; }
    Pattern& playing (std::size_t place) noexcept { return *places[place]->playing; }
    bool hasNew (std::size_t place) const noexcept { return places[place]->coming.load (std::memory_order_relaxed) != nullptr; }
    bool newIsUrgent (std::size_t place) const noexcept { return places[place]->atOnce.load (std::memory_order_relaxed); }
    // True when the new one plays from now on; the one before may not be read again.
    bool take (std::size_t place) noexcept
    {
        auto& p = *places[place];
        if (p.done.load (std::memory_order_acquire) != nullptr)
            return false; // the last one has not been fetched yet
        auto* fresh = p.coming.exchange (nullptr, std::memory_order_acq_rel);
        if (fresh == nullptr)
            return false;
        p.done.store (p.playing, std::memory_order_release);
        p.playing = fresh;
        return true;
    }

private:
    struct Place
    {
        std::atomic<Pattern*> coming { nullptr }, done { nullptr };
        std::atomic<bool> atOnce { true };
        Pattern* playing = nullptr;                      // the audio thread's
        Pattern *newest = nullptr, *waiting = nullptr;   // the writers'
    };
    static void tidy (Place& p) { delete p.done.exchange (nullptr, std::memory_order_acq_rel); }

    void offer (std::size_t place, std::unique_ptr<Pattern> fresh, bool atOnce)
    {
        edited (place);
        auto& p = *places[place];
        auto* mine = fresh.release();
        // Not taken yet, so it is still ours. The place keeps what it held, unless that is the very one taken back here.
        if (auto* unused = p.coming.exchange (nullptr, std::memory_order_acq_rel))
        {
            if (! atOnce && unused == p.newest) // put here but never played: stays the one to edit until the launch
            {
                p.newest = mine;
                atOnce = true;
            }
            delete unused;
        }
        else
            edited (place);
        p.atOnce.store (atOnce, std::memory_order_relaxed);
        p.waiting = atOnce ? nullptr : mine;
        if (atOnce)
            p.newest = mine;
        p.coming.store (mine, std::memory_order_release);
    }

    std::vector<std::unique_ptr<Place>> places;
};
} // namespace omega
