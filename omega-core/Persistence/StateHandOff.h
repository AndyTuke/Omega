#pragma once

#include <juce_data_structures/juce_data_structures.h>

#include <cstring>
#include <type_traits>

namespace omega
{
// Plain data an engine owns (a sequencer's patterns), handed between the audio thread and the host's save and load. The audio
// thread never waits: it only tries the lock, and leaves the exchange to the next block when it is held.
template <typename State>
class StateHandOff
{
public:
    static_assert (std::is_trivially_copyable_v<State>);

    // What a new instance holds, before anything plays: called before the product's captureDefaultState().
    void startWith (const State& initial) noexcept { saved = initial; }
    void prepare() noexcept { published = false; } // publish again in the next block

    // Audio thread, once a block. load takes a State that was read from a project; current gives the engine's, and edits a
    // number that changes whenever it does, so it is only copied then.
    template <typename Load, typename Current, typename Edits>
    void exchange (Load&& load, Current&& current, Edits&& edits) noexcept
    {
        const juce::SpinLock::ScopedTryLockType tried (lock);
        if (! tried.isLocked())
            return;
        if (hasIncoming)
        {
            load (incoming);
            hasIncoming = false;
        }
        else if (published && edits() == publishedEdits)
            return;
        else
            saved = current();
        published = true;
        publishedEdits = edits();
    }

    // Any thread but the audio thread: takes the place of the engine's, as if it had been read from a project.
    void put (const State& s) noexcept
    {
        const juce::SpinLock::ScopedLockType locked (lock);
        incoming = saved = s;
        hasIncoming = true;
    }

    State latest() const noexcept
    {
        const juce::SpinLock::ScopedLockType locked (lock);
        return saved;
    }

    // The host's thread.
    void write (juce::ValueTree& tree, const juce::Identifier& property) const
    {
        const State copy = latest();
        tree.setProperty (property, juce::MemoryBlock (&copy, sizeof (copy)).toBase64Encoding(), nullptr);
    }
    // accept says whether it is one of ours, and may put it right. What does not fit is left alone.
    template <typename Accept>
    void read (const juce::ValueTree& tree, const juce::Identifier& property, Accept&& accept)
    {
        juce::MemoryBlock bytes;
        if (! bytes.fromBase64Encoding (tree.getProperty (property).toString()) || bytes.getSize() != sizeof (State))
            return;
        State loaded;
        std::memcpy (&loaded, bytes.getData(), sizeof (loaded));
        if (! accept (loaded))
            return;
        put (loaded);
    }

private:
    mutable juce::SpinLock lock;
    State saved {}, incoming {};
    bool hasIncoming = false, published = false;
    unsigned publishedEdits = 0;
};
} // namespace omega
