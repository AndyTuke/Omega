#pragma once

#include <Sequencer/TimelineLock.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cmath>
#include <cstdint>
#include <span>

namespace omega
{
// One drum pattern: a row of steps per voice, one bit each (bit 0 = step 1). Plain data, for factory patterns, saves and
// copy and paste.
struct DrumPattern
{
    static constexpr int maxVoices = 24, maxSteps = 64;

    std::array<std::uint64_t, maxVoices> hits {};
    std::array<std::uint64_t, maxVoices> soft {}; // which of the hits have the machine's other strength: soft on most, accented on the RD-9
    std::uint64_t accents = 0;
    int length = 16;
    // For machines that have them. Of the hits: which play only by chance, which are flams, and which play 2, 4 or 8 times in
    // their step (twice alone, often alone, both).
    std::array<std::uint64_t, maxVoices> maybe {}, flam {}, twice {}, often {};
    std::array<int, maxVoices> lengths {}; // of a voice that goes round by itself; 0: with the pattern
    std::array<std::uint64_t, maxVoices> leftOut {}; // the steps a voice leaves out by itself: it closes over them, and goes round sooner than the others
    std::uint64_t skipped = 0; // steps left out: the pattern closes over them, and is that much shorter
    int stepsPerQuarter = 4; // 2 = eighths, 3 = eighth triplets, 4 = sixteenths, 6 = sixteenth triplets, 8 = thirty-seconds

    // For a machine with a voltage in its patterns: where that goes on a step. 0: it stays; else 1 to 255, see levelOf.
    std::array<std::uint8_t, maxSteps> levels {};
    static constexpr std::uint8_t levelOf (float zeroToOne) noexcept { return (std::uint8_t) (1.5f + 254.0f * std::clamp (zeroToOne, 0.0f, 1.0f)); }

    // Twice as long, the second half the same as the first. False, and nothing done, when that is longer than a pattern can be.
    constexpr bool repeat() noexcept
    {
        if (2 * length > maxSteps)
            return false;
        const auto first = (std::uint64_t { 1 } << length) - 1;
        const auto twiceOver = [&] (std::uint64_t& row) { row = (row & first) | (row & first) << length; };
        for (auto* rows : { &hits, &soft, &maybe, &flam, &twice, &often, &leftOut })
            for (auto& row : *rows)
                twiceOver (row);
        twiceOver (accents);
        twiceOver (skipped);
        for (int i = 0; i < length; ++i)
            levels[(std::size_t) (i + length)] = levels[(std::size_t) i];
        length *= 2;
        return true;
    }

    // Everything on a step moves to the next one (way 1) or the one before (-1), round the pattern's end.
    constexpr void shift (int way) noexcept
    {
        const auto all = length >= maxSteps ? ~std::uint64_t { 0 } : (std::uint64_t { 1 } << length) - 1;
        const auto turn = [&] (std::uint64_t& row)
        {
            const auto in = row & all;
            row = ((way > 0 ? in << 1 | in >> (length - 1) : in >> 1 | (in & 1) << (length - 1)) & all) | (row & ~all);
        };
        for (auto* rows : { &hits, &soft, &maybe, &flam, &twice, &often, &leftOut })
            for (auto& row : *rows)
                turn (row);
        turn (accents);
        turn (skipped);
        shiftRow (levels, length, way);
    }
    template <typename Row>
    static constexpr void shiftRow (Row& row, int length, int way) noexcept
    {
        const auto end = row.begin() + length;
        way > 0 ? std::rotate (row.begin(), end - 1, end) : std::rotate (row.begin(), row.begin() + 1, end);
    }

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
        std::uint32_t maybe = 0, flam = 0, twice = 0, often = 0;
        int times (int voice) const noexcept { return 1 << ((twice >> voice & 1u) | (often >> voice & 1u) << 1); }
    };

    // ---- Editing (any thread)

    void setPattern (int index, const DrumPattern& p) noexcept
    {
        auto& s = at (index);
        for (int v = 0; v < maxVoices; ++v)
        {
            s.hits[(size_t) v].store (p.hits[(size_t) v], std::memory_order_relaxed);
            s.soft[(size_t) v].store (p.soft[(size_t) v], std::memory_order_relaxed);
            s.maybe[(size_t) v].store (p.maybe[(size_t) v], std::memory_order_relaxed);
            s.flam[(size_t) v].store (p.flam[(size_t) v], std::memory_order_relaxed);
            s.twice[(size_t) v].store (p.twice[(size_t) v], std::memory_order_relaxed);
            s.often[(size_t) v].store (p.often[(size_t) v], std::memory_order_relaxed);
            s.leftOut[(size_t) v].store (p.leftOut[(size_t) v], std::memory_order_relaxed);
            s.lengths[(size_t) v].store (std::clamp (p.lengths[(size_t) v], 0, maxSteps), std::memory_order_relaxed);
        }
        for (std::size_t i = 0; i < maxSteps; ++i)
            s.levels[i].store (p.levels[i], std::memory_order_relaxed);
        s.accents.store (p.accents, std::memory_order_relaxed);
        s.skipped.store (p.skipped, std::memory_order_relaxed);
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
            p.maybe[(size_t) v] = s.maybe[(size_t) v].load (std::memory_order_relaxed);
            p.flam[(size_t) v] = s.flam[(size_t) v].load (std::memory_order_relaxed);
            p.twice[(size_t) v] = s.twice[(size_t) v].load (std::memory_order_relaxed);
            p.often[(size_t) v] = s.often[(size_t) v].load (std::memory_order_relaxed);
            p.leftOut[(size_t) v] = s.leftOut[(size_t) v].load (std::memory_order_relaxed);
            p.lengths[(size_t) v] = s.lengths[(size_t) v].load (std::memory_order_relaxed);
        }
        for (std::size_t i = 0; i < maxSteps; ++i)
            p.levels[i] = s.levels[i].load (std::memory_order_relaxed);
        p.accents = s.accents.load (std::memory_order_relaxed);
        p.skipped = s.skipped.load (std::memory_order_relaxed);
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
        if (! on)
            for (auto* row : { &at (index).maybe, &at (index).flam, &at (index).twice, &at (index).often })
                setBit ((*row)[(size_t) voice], stepIndex, false);
    }
    void setChance (int index, int voice, int stepIndex, bool on) noexcept { setBit (at (index).maybe[(size_t) voice], stepIndex, on); }
    void setFlam (int index, int voice, int stepIndex, bool on) noexcept { setBit (at (index).flam[(size_t) voice], stepIndex, on); }
    void setTimes (int index, int voice, int stepIndex, int times) noexcept // 1, 2, 4 or 8
    {
        setBit (at (index).twice[(size_t) voice], stepIndex, times == 2 || times == 8);
        setBit (at (index).often[(size_t) voice], stepIndex, times >= 4);
    }
    void setVoiceLength (int index, int voice, int steps) noexcept { at (index).lengths[(size_t) voice].store (std::clamp (steps, 0, maxSteps), std::memory_order_relaxed); }
    void setLeftOut (int index, int voice, int stepIndex, bool on) noexcept { setBit (at (index).leftOut[(size_t) voice], stepIndex, on); } // by this voice alone
    void setAccent (int index, int stepIndex, bool on) noexcept { setBit (at (index).accents, stepIndex, on); }
    void setSkipped (int index, int stepIndex, bool on) noexcept { setBit (at (index).skipped, stepIndex, on); }
    void skipNone (int index) noexcept { at (index).skipped.store (0, std::memory_order_relaxed); }
    bool isSkipped (int index, int stepIndex) const noexcept { return stepIndex >= 0 && stepIndex < maxSteps && (at (index).skipped.load (std::memory_order_relaxed) >> stepIndex & 1) != 0; }
    void setLevel (int index, int stepIndex, float zeroToOne) noexcept // below 0: none there
    {
        if (stepIndex >= 0 && stepIndex < maxSteps)
            at (index).levels[(size_t) stepIndex].store (zeroToOne < 0.0f ? std::uint8_t { 0 } : DrumPattern::levelOf (zeroToOne), std::memory_order_relaxed);
    }
    float levelOn (int index, int stepIndex) const noexcept // 0 to 1, or -1 for none there
    {
        const int l = stepIndex < 0 || stepIndex >= maxSteps ? 0 : at (index).levels[(size_t) stepIndex].load (std::memory_order_relaxed);
        return l == 0 ? -1.0f : (float) (l - 1) / 254.0f;
    }
    void setLength (int index, int steps) noexcept { at (index).length.store (std::clamp (steps, 1, maxSteps), std::memory_order_relaxed); }

    bool isEmpty (int index) const noexcept // no voice has a hit in it
    {
        const auto& rows = at (index).hits;
        return std::all_of (rows.begin(), rows.end(), [] (const auto& row) { return row.load (std::memory_order_relaxed) == 0; });
    }
    int lengthOf (int index) const noexcept { return at (index).length.load (std::memory_order_relaxed); }

    // Plays from the next time the pattern now playing comes round to its first step, or at once when stopped.
    void selectPattern (int index) noexcept { wanted.store (std::clamp (index, 0, numSlots - 1), std::memory_order_relaxed); }
    int selectedPattern() const noexcept { return wanted.load (std::memory_order_relaxed); }

    // A song: patterns played one after another, round and round, in place of the selected one. Empty: no song. It starts,
    // like a pattern, when the one now playing comes to its end.
    static constexpr int maxSongParts = 256;
    void setSong (std::span<const int> order) noexcept
    {
        const auto count = std::min (order.size(), (std::size_t) maxSongParts);
        for (std::size_t i = 0; i < count; ++i)
            song[i].store (std::clamp (order[i], 0, numSlots - 1), std::memory_order_relaxed);
        songParts.store ((int) count, std::memory_order_relaxed);
    }
    // The part a song starts from; a host's timeline goes before it. And at the end of the part now playing, on to this one.
    void setSongStart (int which) noexcept { songStart.store (std::max (0, which), std::memory_order_relaxed); }
    void leapToSongPart (int which) noexcept { partLeap.store (which, std::memory_order_relaxed); }
    bool hasSong() const noexcept { return songParts.load (std::memory_order_relaxed) > 0; }

    // The next pulse plays this step of the pattern now playing, which goes on from there.
    void jumpTo (int stepIndex) noexcept { jump.store (std::clamp (stepIndex, 0, maxSteps - 1), std::memory_order_relaxed); }

    // ---- Playing (audio thread)

    // One clock pulse: moves to the next step and says what plays on it.
    Hits pulse() noexcept
    {
        const int leap = jump.exchange (-1, std::memory_order_relaxed);
        int next = step < 0 ? -1 : stepAfter (step);
        if (leap >= 0 && (stepsOf (playing) >> leap & 1) != 0)
            next = leap;
        if (next < 0)
        {
            const int to = partLeap.exchange (-1, std::memory_order_relaxed);
            if (step >= 0 && part >= 0)
                part = to >= 0 ? to : part + 1;
            takeUp();
            next = std::countr_zero (stepsOf (playing));
            ++round;
        }
        step = next;
        return hitsOn (step);
    }

    // The step the pattern now playing goes on to: its first again after its last.
    int nextStep() const noexcept
    {
        const int next = stepAfter (step);
        return next < 0 ? std::countr_zero (stepsOf (playing)) : next;
    }

    // How many steps of a pattern are played: its length, but for the ones left out.
    int stepsPlayed (int index) const noexcept { return std::popcount (stepsOf (index)); }

    // The steps the playing pattern plays, counted from 0: which of them one is, and which step is that one.
    int numberOf (int stepIndex) const noexcept { return std::popcount (stepsOf (playing) & ((std::uint64_t { 1 } << std::clamp (stepIndex, 0, maxSteps - 1)) - 1)); }
    int stepNumbered (int which) const noexcept { return stepNumber (stepsOf (playing), std::clamp (which, 0, stepsPlayed (playing) - 1)); }

    // What the playing pattern has on one of its steps; a voice with a length of its own is where that takes it.
    Hits hitsOn (int which) const noexcept { return hitsOf (playing, which, std::max<std::int64_t> (0, round)); }

    // The same of any pattern, when it has gone round so many times.
    Hits hitsOf (int index, int which, std::int64_t timesRound) const noexcept
    {
        Hits out;
        out.step = which;
        const auto& s = at (index);
        for (int v = 0; v < maxVoices; ++v)
        {
            const auto i = (size_t) v;
            const int place = placeOf (index, v, which, timesRound);
            const auto has = [place] (const std::atomic<std::uint64_t>& row) { return (std::uint32_t) (row.load (std::memory_order_relaxed) >> place & 1); };
            if (has (s.hits[i]) == 0)
                continue;
            out.voices |= 1u << v;
            out.soft |= has (s.soft[i]) << v;
            out.maybe |= has (s.maybe[i]) << v;
            out.flam |= has (s.flam[i]) << v;
            out.twice |= has (s.twice[i]) << v;
            out.often |= has (s.often[i]) << v;
        }
        out.accent = (s.accents.load (std::memory_order_relaxed) >> which & 1) != 0;
        return out;
    }

    // Where a voice is in its own row while the pattern is on a step: only a length of its own, or steps it leaves out by itself, make the two differ.
    int placeOf (int index, int voice, int which, std::int64_t timesRound) const noexcept
    {
        const auto& s = at (index);
        const int own = s.lengths[(size_t) voice].load (std::memory_order_relaxed), length = s.length.load (std::memory_order_relaxed);
        const auto left = s.leftOut[(size_t) voice].load (std::memory_order_relaxed);
        if (own == 0 && left == 0)
            return which;
        const auto steps = keptOf (own == 0 ? length : own, left);
        return stepNumber (steps, (int) ((timesRound * length + which) % std::popcount (steps)));
    }
    int placeNow (int voice) const noexcept { return step < 0 ? -1 : placeOf (playing, voice, step, std::max<std::int64_t> (0, round)); } // of the step now playing
    int stepsPlayedBy (int index, int voice) const noexcept // before the voice begins again
    {
        const auto& s = at (index);
        const int own = s.lengths[(size_t) voice].load (std::memory_order_relaxed);
        const auto left = s.leftOut[(size_t) voice].load (std::memory_order_relaxed);
        return own == 0 && left == 0 ? stepsPlayed (index) : std::popcount (keptOf (own == 0 ? lengthOf (index) : own, left));
    }

    // The host's timeline started, looped or jumped (TimelineLock): lastPulse is the last pulse already played, so the
    // next pulse() plays the step after it. pulsesPerQuarter matters to a song whose patterns have steps of different sizes.
    void place (std::int64_t lastPulse, double pulsesPerQuarter = 0.0) noexcept
    {
        jump.store (-1, std::memory_order_relaxed);
        partLeap.store (-1, std::memory_order_relaxed);
        part = 0;
        takeUp();
        step = -1;
        round = -1;
        if (lastPulse < 0)
            return;
        if (pulsesPerQuarter > 0.0 && part >= 0 && songIsMixed())
            return placeInTime ((double) (lastPulse + 1) / pulsesPerQuarter);

        // Once round is the pattern, or all of the song: find the part, then the step, that so many pulses reach.
        const int parts = part < 0 ? 1 : songParts.load (std::memory_order_relaxed);
        int whole = 0;
        for (int i = 0; i < parts; ++i)
            whole += stepsPlayed (part < 0 ? playing : inSong (i));
        int left = TimelineLock::wrap (lastPulse, whole);
        round = lastPulse / whole;
        while (part >= 0 && left >= stepsPlayed (playing))
        {
            left -= stepsPlayed (playing);
            ++part;
            takeUp();
        }
        step = stepNumber (stepsOf (playing), std::min (left, stepsPlayed (playing) - 1));
    }

    void rewind() noexcept // the next pulse plays step 1
    {
        step = part = -1;
        round = -1;
        jump.store (-1, std::memory_order_relaxed);
        partLeap.store (-1, std::memory_order_relaxed);
        takeUp();
    }

    int playingPattern() const noexcept { return playing; }
    int playingStep() const noexcept { return step; } // -1 before the first
    int playingSongPart() const noexcept { return part; } // -1 with no song
    std::int64_t timesRound() const noexcept { return round; }  // how often it had been played before: from the start, or from the song's
    int stepsPerQuarter() const noexcept { return at (playing).stepsPerQuarter.load (std::memory_order_relaxed); }

private:
    static constexpr int maxStepsPerQuarter = 24;

    struct Stored
    {
        std::array<std::atomic<std::uint64_t>, maxVoices> hits {}, soft {}, maybe {}, flam {}, twice {}, often {}, leftOut {};
        std::array<std::atomic<int>, maxVoices> lengths {};
        std::array<std::atomic<std::uint8_t>, maxSteps> levels {};
        std::atomic<std::uint64_t> accents { 0 }, skipped { 0 };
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

    // The steps a pattern plays, a bit each. With all of them left out, none is.
    std::uint64_t stepsOf (int index) const noexcept
    {
        return keptOf (lengthOf (index), at (index).skipped.load (std::memory_order_relaxed));
    }
    static std::uint64_t keptOf (int length, std::uint64_t left) noexcept // with none left, all of them
    {
        const auto all = length >= maxSteps ? ~std::uint64_t { 0 } : (std::uint64_t { 1 } << length) - 1;
        return (all & ~left) == 0 ? all : all & ~left;
    }
    static int stepNumber (std::uint64_t steps, int which) noexcept // of those there are, counted from 0
    {
        for (; which > 0; --which)
            steps &= steps - 1; // without its lowest
        return std::countr_zero (steps);
    }
    // -1 when none is left.
    int stepAfter (int which) const noexcept
    {
        const auto left = which >= maxSteps - 1 ? 0 : stepsOf (playing) & (~std::uint64_t { 0 } << (which + 1));
        return left == 0 ? -1 : std::countr_zero (left);
    }

    int stepsPerQuarterOf (int index) const noexcept { return at (index).stepsPerQuarter.load (std::memory_order_relaxed); }
    double quartersOf (int index) const noexcept { return (double) stepsPlayed (index) / stepsPerQuarterOf (index); }
    bool songIsMixed() const noexcept
    {
        for (int i = songParts.load (std::memory_order_relaxed); --i > 0;)
            if (stepsPerQuarterOf (inSong (i)) != stepsPerQuarterOf (inSong (0)))
                return true;
        return false;
    }
    // The next pulse comes so many quarter notes into the song: the step it plays is the first from there on.
    void placeInTime (double quarters) noexcept
    {
        constexpr double nearly = 1.0e-6;
        const int parts = songParts.load (std::memory_order_relaxed);
        double whole = 0.0;
        for (int i = 0; i < parts; ++i)
            whole += quartersOf (inSong (i));
        const double rounds = std::floor (quarters / whole + nearly);
        double left = std::max (0.0, quarters - rounds * whole);
        round = (std::int64_t) rounds;
        for (part = 0; part + 1 < parts && left >= quartersOf (inSong (part)) - nearly; ++part)
            left -= quartersOf (inSong (part));
        int next = (int) std::ceil (left * stepsPerQuarterOf (inSong (part)) - nearly);
        if (next >= stepsPlayed (inSong (part))) // past the part's last step: the next part's first
        {
            next = 0;
            part = (part + 1) % parts;
            round += part == 0 ? 1 : 0;
        }
        if (next == 0) // stand on the last step of the part before it
        {
            round -= part == 0 ? 1 : 0;
            part = (part + parts - 1) % parts;
            next = stepsPlayed (inSong (part));
        }
        takeUp();
        step = stepNumber (stepsOf (playing), next - 1);
    }

    int inSong (int which) const noexcept { return song[(size_t) which % maxSongParts].load (std::memory_order_relaxed); }
    // The pattern to play now: the song's at its part, or the selected one.
    void takeUp() noexcept
    {
        const int parts = songParts.load (std::memory_order_relaxed);
        part = parts == 0 ? -1 : (part < 0 ? songStart.load (std::memory_order_relaxed) : part) % parts;
        playing = part < 0 ? selectedPattern() : inSong (part);
    }

    Stored& at (int index) noexcept { return patterns[(size_t) std::clamp (index, 0, numSlots - 1)]; }
    const Stored& at (int index) const noexcept { return patterns[(size_t) std::clamp (index, 0, numSlots - 1)]; }

    std::array<Stored, numSlots> patterns {};
    std::atomic<int> wanted { 0 }, jump { -1 };
    std::array<std::atomic<int>, maxSongParts> song {};
    std::atomic<int> songParts { 0 }, songStart { 0 }, partLeap { -1 };
    int playing = 0, step = -1, part = -1;
    std::int64_t round = -1;
};
} // namespace omega
