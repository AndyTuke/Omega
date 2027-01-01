#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_data_structures/juce_data_structures.h>

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <span>
#include <vector>

namespace omega
{
// A sampler's numbered places, each with one of its own sounds or one of the player's. A file is read, made mono at the
// machine's rate and 16 bits, and saved with the project, all off the audio thread, which gets no more than a pointer: it takes a
// new sound when it is ready to, and hands the old one back to be freed. One lock keeps a host that saves on a thread of its own
// from reading a sound being replaced; the audio thread never touches it.
class SampleBank
{
public:
    using Values = std::vector<std::int16_t>;
    using View = std::span<const std::int16_t>;

    // machineSound: what a place has until the player puts something else there; it must last as long as the program.
    // mostBytes: how much of the player's sound a project may hold, as saved.
    SampleBank (int numPlaces, double rate, std::size_t mostBytes, std::function<View (int place)> machineSound);
    ~SampleBank();

    // ---- Any thread but the audio thread
    void ensure (int place);                                        // sees to it that the place has its sound ready
    juce::Result load (int place, const juce::File&);               // the player's own
    juce::Result load (int place, const juce::String& name, Values);
    void clear (int place);                                         // the machine's again
    juce::String nameOf (int place) const;                          // empty for the machine's
    Values valuesOf (int place) const;                              // a copy, whosever it is
    int ownLength (int place) const;                                // how many values the player's own has there, or 0
    void tidy();                                                    // frees what the audio thread is done with: call it now and then
    void write (juce::ValueTree& state) const;
    static bool isIn (const juce::ValueTree& state);                // it says something of samples
    void read (const juce::ValueTree& state);                       // a place not in it goes back to the machine's; a state that says nothing of samples changes nothing

    // ---- Audio thread, once a block. take (place, View): the place has this sound from now on, and the one before may not be
    // read again once it returns.
    template <typename Take>
    void takeNew (Take&& take) noexcept
    {
        if (! hasNew.exchange (false, std::memory_order_acquire))
            return;
        for (int i = 0; i < (int) places.size(); ++i)
        {
            auto& p = *places[(std::size_t) i];
            if (p.coming.load (std::memory_order_relaxed) == nullptr)
                continue;
            if (p.done.load (std::memory_order_acquire) != nullptr) // the last one has not been fetched yet: the next block will do
            {
                hasNew.store (true, std::memory_order_relaxed);
                continue;
            }
            if (auto* fresh = p.coming.exchange (nullptr, std::memory_order_acq_rel))
            {
                take (i, fresh->view);
                p.done.store (p.playing, std::memory_order_release);
                p.playing = fresh;
            }
        }
    }

private:
    struct Sound { Values values; View view; };
    struct Place
    {
        std::atomic<Sound*> coming { nullptr }, done { nullptr };
        Sound* playing = nullptr; // the audio thread's
        bool isReady = false;     // these four: under the lock
        juce::String name, saved; // of the player's own: FLAC in base64
        int length = 0;           // and how many values it is
    };
    void offer (Place&, std::unique_ptr<Sound>);
    void clearLocked (int place);
    juce::String encoded (const Values&) const;
    Values decoded (const juce::String&) const;

    const double rate;
    const std::size_t mostBytes;
    const std::function<View (int)> machineSound;
    std::vector<std::unique_ptr<Place>> places;
    std::atomic<bool> hasNew { false };
    juce::CriticalSection lock;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SampleBank)
};
} // namespace omega
