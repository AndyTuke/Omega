#pragma once

#include <Sequencer/DrumSequencer.h>

#include <memory>

namespace omega
{
// One note on a step: as short as a sixteenth of a step or as long as a whole sequence, and as late in its step as it was played.
struct StepNote
{
    static constexpr int partsOfStep = 16, latePartsOfStep = 64, longest = 1023;

    int note = 0;                       // MIDI
    int velocity = 0;                   // 0: there is none
    int length = partsOfStep * 3 / 4;   // in sixteenths of a step
    int lateness = 0;                   // in 64ths of a step
    bool slide = false;                 // held into the next step, whose note it glides to
    bool accent = false;

    bool isThere() const noexcept { return velocity > 0; }

    constexpr std::uint32_t packed() const noexcept
    {
        return (std::uint32_t) std::clamp (note, 0, 127) | (std::uint32_t) std::clamp (velocity, 0, 127) << 7 | (std::uint32_t) std::clamp (length, 1, longest) << 14
             | (std::uint32_t) std::clamp (lateness, 0, latePartsOfStep - 1) << 24 | (slide ? 1u << 30 : 0u) | (accent ? 1u << 31 : 0u);
    }
    static constexpr StepNote from (std::uint32_t p) noexcept
    {
        return { (int) (p & 127u), (int) (p >> 7 & 127u), (int) (p >> 14 & 1023u), (int) (p >> 24 & 63u), (p >> 30 & 1u) != 0, (p >> 31 & 1u) != 0 };
    }
    bool operator== (const StepNote&) const = default;
};

// The notes that belong to a DrumSequencer's patterns: for each pattern and line, so many to a step. Whether a step sounds is
// the sequencer's own bit for that line, so one switched off keeps its notes. A note is one atomic word: any thread may read and
// write it at any time.
class StepNotes
{
public:
    static constexpr int maxSteps = DrumPattern::maxSteps;

    StepNotes (int patternCount, int lineCount, int notesPerStep)
        : patterns (patternCount), lines (lineCount), perStep (notesPerStep), values (std::make_unique<std::atomic<std::uint32_t>[]> ((std::size_t) (patternCount * lineCount * notesPerStep * maxSteps))) {}

    int numPatterns() const noexcept { return patterns; }
    int numLines() const noexcept { return lines; }
    int notesPerStep() const noexcept { return perStep; }

    StepNote note (int pattern, int line, int step, int which = 0) const noexcept { return StepNote::from (at (pattern, line, step, which).load (std::memory_order_relaxed)); }
    void setNote (int pattern, int line, int step, const StepNote& n, int which = 0) noexcept { at (pattern, line, step, which).store (n.isThere() ? n.packed() : 0u, std::memory_order_relaxed); }

    bool hasNotes (int pattern, int line, int step) const noexcept
    {
        for (int i = 0; i < perStep; ++i)
            if (note (pattern, line, step, i).isThere())
                return true;
        return false;
    }
    bool hasNotes (int pattern, int line) const noexcept
    {
        for (int s = 0; s < maxSteps; ++s)
            if (hasNotes (pattern, line, s))
                return true;
        return false;
    }
    void clear (int pattern, int line, int step) noexcept
    {
        for (int i = 0; i < perStep; ++i)
            setNote (pattern, line, step, {}, i);
    }
    void clear (int pattern, int line) noexcept
    {
        for (int s = 0; s < maxSteps; ++s)
            clear (pattern, line, s);
    }
    // One more on a step; the first of them makes room when it is full. A note that is there already is only changed.
    void add (int pattern, int line, int step, const StepNote& n) noexcept
    {
        for (int i = 0; i < perStep; ++i)
            if (const auto there = note (pattern, line, step, i); ! there.isThere() || there.note == n.note)
                return setNote (pattern, line, step, n, i);
        for (int i = 0; i + 1 < perStep; ++i)
            setNote (pattern, line, step, note (pattern, line, step, i + 1), i);
        setNote (pattern, line, step, n, perStep - 1);
    }

    void copy (int from, int to) noexcept
    {
        each ([&] (int l, int s, int i) { setNote (to, l, s, note (from, l, s, i), i); });
    }
    void shift (int pattern, int length, int way) noexcept // as DrumPattern's
    {
        for (int l = 0; l < lines; ++l)
            for (int i = 0; i < perStep; ++i)
            {
                std::array<StepNote, maxSteps> row;
                for (int s = 0; s < maxSteps; ++s)
                    row[(std::size_t) s] = note (pattern, l, s, i);
                DrumPattern::shiftRow (row, length, way);
                for (int s = 0; s < maxSteps; ++s)
                    setNote (pattern, l, s, row[(std::size_t) s], i);
            }
    }
    // The steps from length on as those before it: for a pattern made twice as long.
    void repeat (int pattern, int length) noexcept
    {
        each ([&] (int l, int s, int i) { if (s < length && s + length < maxSteps) setNote (pattern, l, s + length, note (pattern, l, s, i), i); });
    }

private:
    template <typename Do>
    void each (Do&& what) const noexcept
    {
        for (int l = 0; l < lines; ++l)
            for (int s = 0; s < maxSteps; ++s)
                for (int i = 0; i < perStep; ++i)
                    what (l, s, i);
    }
    std::atomic<std::uint32_t>& at (int pattern, int line, int step, int which) const noexcept
    {
        return values[(std::size_t) (((std::clamp (pattern, 0, patterns - 1) * lines + line) * maxSteps + std::clamp (step, 0, maxSteps - 1)) * perStep + which)];
    }

    int patterns, lines, perStep;
    std::unique_ptr<std::atomic<std::uint32_t>[]> values;
};
} // namespace omega
