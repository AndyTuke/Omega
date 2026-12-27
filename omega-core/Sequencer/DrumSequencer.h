#pragma once

#include <Sequencer/TimelineLock.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>

namespace omega
{
// One drum pattern: a row of steps per voice, one bit each (bit 0 = step 1). Plain data, for factory patterns, saves and
// copy and paste.
struct DrumPattern
{
    static constexpr int maxVoices = 24, maxSteps = 64;

    std::array<std::uint64_t, maxVoices> hits {};
    std::array<std::uint64_t, maxVoices> soft {}; // which of the hits are soft ones, on a machine that has them
    std::uint64_t accents = 0;
    int length = 16;
    int stepsPerQuarter = 4; // 2 = eighths, 3 = eighth triplets, 4 = sixteenths, 6 = sixteenth triplets, 8 = thirty-seconds

    bool operator== (const DrumPattern&) const = default;
};

// A row written as text, x for a hit: "x...x...". For tables of factory patterns, read by the compiler.
constexpr std::uint64_t drumRow (const char* text) noexcept
{
    std::uint64_t row = 0;
    for (int i = 0; text[i] != 0 && i < DrumPattern::maxSteps; ++i)
        if (text[i] == 'x')
            row |= std::uint64_t { 1 } << i;
    return row;
}

// The 16-key drum sequencer every Omega drum machine shares: a bank of patterns, one playing and one waiting for the
// next bar line. It has no clock of its own: DrumPlayer calls pulse() once per step.
//
// Threads: the window edits steps while the audio thread plays them. Each row is one atomic word, so there is nothing
// to lock and a step is never half written. pulse(), place() and rewind() belong to the audio thread.
class DrumSequencer
{
public:
    static constexpr int maxVoices = DrumPattern::maxVoices, maxSteps = DrumPattern::maxSteps;
    static constexpr int numPatterns = 32; // 16 keys, A and B: the ones a player edits and saves
    static constexpr int numSlots = numPatterns + 36; // and room for rhythms of the machine's own, which stay as they are

    struct Hits
    {
        std::uint32_t voices = 0; // bit v = voice v plays now
        std::uint32_t soft = 0;   // the same, for those that play softly
        bool accent = false;
        int step = -1;
        bool has (int voice) const noexcept { return (voices >> voice & 1u) != 0; }
        bool isSoft (int voice) const noexcept { return (soft >> voice & 1u) != 0; }
    };

    // ---- Editing (any thread)

    void setPattern (int index, const DrumPattern& p) noexcept
    {
        auto& s = at (index);
        for (int v = 0; v < maxVoices; ++v)
        {
            s.hits[(size_t) v].store (p.hits[(size_t) v], std::memory_order_relaxed);
            s.soft[(size_t) v].store (p.soft[(size_t) v], std::memory_order_relaxed);
        }
        s.accents.store (p.accents, std::memory_order_relaxed);
        s.length.store (std::clamp (p.length, 1, maxSteps), std::memory_order_relaxed);
        s.stepsPerQuarter.store (std::clamp (p.stepsPerQuarter, 1, maxStepsPerQuarter), std::memory_order_relaxed);
    }

    DrumPattern pattern (int index) const noexcept
    {
        const auto& s = at (index);
        DrumPattern p;
        for (int v = 0; v < maxVoices; ++v)
        {
            p.hits[(size_t) v] = s.hits[(size_t) v].load (std::memory_order_relaxed);
            p.soft[(size_t) v] = s.soft[(size_t) v].load (std::memory_order_relaxed);
        }
        p.accents = s.accents.load (std::memory_order_relaxed);
        p.length = s.length.load (std::memory_order_relaxed);
        p.stepsPerQuarter = s.stepsPerQuarter.load (std::memory_order_relaxed);
        return p;
    }

    void setHit (int index, int voice, int stepIndex, bool on, bool soft = false) noexcept
    {
        if (voice < 0 || voice >= maxVoices)
            return;
        setBit (at (index).soft[(size_t) voice], stepIndex, on && soft);
        setBit (at (index).hits[(size_t) voice], stepIndex, on);
    }
    void setAccent (int index, int stepIndex, bool on) noexcept { setBit (at (index).accents, stepIndex, on); }
    void setLength (int index, int steps) noexcept { at (index).length.store (std::clamp (steps, 1, maxSteps), std::memory_order_relaxed); }

    int lengthOf (int index) const noexcept { return at (index).length.load (std::memory_order_relaxed); }

    // Plays from the next time the pattern now playing comes round to its first step, or at once when stopped.
    void selectPattern (int index) noexcept { wanted.store (std::clamp (index, 0, numSlots - 1), std::memory_order_relaxed); }
    int selectedPattern() const noexcept { return wanted.load (std::memory_order_relaxed); }

    // ---- Playing (audio thread)

    // One clock pulse: moves to the next step and says what plays on it.
    Hits pulse() noexcept
    {
        int next = step + 1;
        if (step < 0 || next >= at (playing).length.load (std::memory_order_relaxed))
        {
            playing = selectedPattern();
            next = 0;
            ++round;
        }
        step = next;
        return hitsOn (step);
    }

    // What the playing pattern has on one of its steps.
    Hits hitsOn (int which) const noexcept
    {
        Hits out;
        out.step = which;
        const auto& s = at (playing);
        const auto bit = std::uint64_t { 1 } << which;
        for (int v = 0; v < maxVoices; ++v)
            if ((s.hits[(size_t) v].load (std::memory_order_relaxed) & bit) != 0)
            {
                out.voices |= 1u << v;
                if ((s.soft[(size_t) v].load (std::memory_order_relaxed) & bit) != 0)
                    out.soft |= 1u << v;
            }
        out.accent = (s.accents.load (std::memory_order_relaxed) & bit) != 0;
        return out;
    }

    // The host's timeline started, looped or jumped (TimelineLock): lastPulse is the last pulse already played, so the
    // next pulse() plays the step after it.
    void place (std::int64_t lastPulse) noexcept
    {
        playing = selectedPattern();
        const int length = at (playing).length.load (std::memory_order_relaxed);
        step = lastPulse < 0 ? -1 : TimelineLock::wrap (lastPulse, length);
        round = lastPulse < 0 ? -1 : lastPulse / length;
    }

    void rewind() noexcept { step = -1; round = -1; playing = selectedPattern(); } // the next pulse plays step 1

    int playingPattern() const noexcept { return playing; }
    int playingStep() const noexcept { return step; } // -1 before the first
    std::int64_t timesRound() const noexcept { return round; }  // how often it had been played before: from the start, or from the song's
    int stepsPerQuarter() const noexcept { return at (playing).stepsPerQuarter.load (std::memory_order_relaxed); }

private:
    static constexpr int maxStepsPerQuarter = 24;

    struct Stored
    {
        std::array<std::atomic<std::uint64_t>, maxVoices> hits {}, soft {};
        std::atomic<std::uint64_t> accents { 0 };
        std::atomic<int> length { 16 }, stepsPerQuarter { 4 };
    };

    static void setBit (std::atomic<std::uint64_t>& row, int bit, bool on) noexcept
    {
        if (bit < 0 || bit >= maxSteps)
            return;
        const auto mask = std::uint64_t { 1 } << bit;
        if (on) row.fetch_or (mask, std::memory_order_relaxed);
        else    row.fetch_and (~mask, std::memory_order_relaxed);
    }

    Stored& at (int index) noexcept { return patterns[(size_t) std::clamp (index, 0, numSlots - 1)]; }
    const Stored& at (int index) const noexcept { return patterns[(size_t) std::clamp (index, 0, numSlots - 1)]; }

    std::array<Stored, numSlots> patterns {};
    std::atomic<int> wanted { 0 };
    int playing = 0, step = -1;
    std::int64_t round = -1;
};
} // namespace omega
