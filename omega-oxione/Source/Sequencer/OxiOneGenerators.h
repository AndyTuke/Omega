#pragma once

#include "Sequencer/OxiOnePattern.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace omega::oxione
{
// What GEN and RANDOM write into a line. Both take the pattern as it was when their page was opened, so that a knob turned
// there and back gives the same music again. JUCE-free; run where the panel edits, under the project's lock.

// Pulses spread as evenly as they go over a length, turned by some steps.
inline bool euclid (int at, int length, int pulses, int turned) noexcept
{
    if (length <= 0 || pulses <= 0)
        return false;
    const int place = (((at - turned) % length) + length) % length;
    return place * std::min (pulses, length) % length < std::min (pulses, length);
}

struct EuclidSettings
{
    enum Order { linear, random, pingPong, shuffle, numOrders };
    enum Lock { free, pitch, rhythm, both, numLocks };
    enum Logic { andBoth, eitherOr, accent, numLogics };
    int length = 16, pulses = 4, turned = 0, density = 0, noteRange = 0, noteChance = 0, octaves = 0;
    bool inverted = false;
    int tie = 0, length2 = 16, turned2 = 0, order = linear, lock = free, pulses2 = 0, logic = accent, velocity = 0;
};
struct RandomSettings
{
    enum : int { flip = -3, pitch, order, human, least = flip, most = 100 }; // of density; from 1 up, percent
    int bias = 0, range = 7, amount = 50, density = 50;
};

namespace generate
{
struct Source { std::array<int, 128> notes {}; int count = 0; }; // the notes that are there already, in the order they play
inline Source notesOf (const Pattern& p, int row, int otherwise)
{
    Source s;
    const auto& t = p.tracks[(size_t) row];
    for (int i = t.first(); i < t.first() + t.length() && s.count < 128; ++i)
        if (const auto& step = p.steps[(size_t) row][(size_t) i]; step.isOn())
            s.notes[(size_t) s.count++] = Notes::at (step.notes, 0);
    if (s.count == 0)
        s.notes[(size_t) s.count++] = otherwise;
    return s;
}
inline int pick (const Source& s, int k, int order, int seed) noexcept
{
    const int n = s.count;
    switch (order)
    {
        case EuclidSettings::random:   return s.notes[(size_t) std::min (n - 1, (int) (luck (k, seed, 21) * (float) n))];
        case EuclidSettings::pingPong: { const int at = n < 2 ? 0 : k % (2 * n - 2); return s.notes[(size_t) (at < n ? at : 2 * n - 2 - at)]; }
        case EuclidSettings::shuffle: // each of them once in every n, in another order each time
        {
            const int turn = k / n, place = k % n;
            std::array<int, 128> all = s.notes;
            for (int i = n - 1; i > 0; --i)
                std::swap (all[(size_t) i], all[(size_t) std::min (i, (int) (luck (turn * 128 + i, seed, 22) * (float) (i + 1)))]);
            return all[(size_t) place];
        }
        default: return s.notes[(size_t) (k % n)];
    }
}
inline void set (Step& step, std::uint64_t notes, int velocity, int gatePercent) noexcept
{
    step.notes = notes;
    step.changeSound ([&] (Sound& s) { s.velocity = std::clamp (velocity, 1, 127); s.gate = gatePercent; s.muted = false; });
}

inline void withEuclid (Pattern& to, const Pattern& was, int row, const EuclidSettings& e, int base, int seed)
{
    const auto& t = to.tracks[(size_t) row];
    const auto scale = to.scaleOnRoot();
    const bool drum = to.rows() > 1, keepsPitch = e.lock == EuclidSettings::pitch || e.lock == EuclidSettings::both, keepsRhythm = e.lock == EuclidSettings::rhythm || e.lock == EuclidSettings::both;
    const auto source = notesOf (was, row, base);
    int hits = 0;
    for (int i = 0; i < t.length(); ++i)
    {
        const size_t at = (size_t) (t.first() + i);
        const auto& old = was.steps[(size_t) row][at];
        auto& step = to.steps[(size_t) row][at];
        const bool one = euclid (i, e.length, e.pulses, e.turned) != e.inverted, two = euclid (i, e.length2, e.pulses2, e.turned2) != (e.inverted && e.pulses2 > 0);
        bool on = one, strong = false;
        if (e.pulses2 > 0)
        {
            if (e.logic == EuclidSettings::andBoth)       on = one && two;
            else if (e.logic == EuclidSettings::eitherOr) on = one != two;
            else                                          strong = one && two;
        }
        if (e.density > 0)
            on = on || luck (i, seed, 11) * 100.0f < (float) e.density;
        else if (e.density < 0)
            on = on && luck (i, seed, 12) * 100.0f >= (float) -e.density;
        if (keepsRhythm)
            on = old.isOn();
        if (! on)
        {
            step = Step();
            continue;
        }
        int note = pick (source, hits, e.order, seed);
        ++hits;
        if (keepsPitch && old.isOn())
            note = Notes::at (old.notes, 0);
        else if (! keepsPitch && luck (i, seed, 13) * 100.0f < (float) e.noteChance)
        {
            note += (int) std::floor (luck (i, seed, 14) * (float) (e.noteRange + 1));
            if (e.octaves != 0)
                note += 12 * (e.octaves > 0 ? 1 : -1) * (int) std::floor (luck (i, seed, 15) * (float) (std::abs (e.octaves) + 1));
            if (! drum)
                note = scale.snapped (note);
        }
        if (step.isOn() || old.isOn())
            step = old; // whatever else the step was set to stays
        const int velocity = (strong ? 115 : 75) + (int) std::lround ((luck (i, seed, 16) * 2.0f - 1.0f) * (float) e.velocity * 0.5f);
        set (step, keepsPitch && old.isOn() ? old.notes.get() : Notes::only (note), velocity, luck (i, seed, 17) * 100.0f < (float) e.tie ? (int) gate::tie : 50);
    }
}

inline void withRandom (Pattern& to, const Pattern& was, int row, const RandomSettings& r, int base, int seed)
{
    const auto& t = to.tracks[(size_t) row];
    const auto scale = to.scaleOnRoot();
    const bool drum = to.rows() > 1;
    const int first = t.first(), length = t.length();
    auto& steps = to.steps[(size_t) row];
    const auto& old = was.steps[(size_t) row];
    const auto noteFor = [&] (int i, int which)
    {
        int note = base + r.bias;
        if (luck (i * 8 + which, seed, 31) * 100.0f < (float) r.amount)
            note += (int) std::floor (luck (i * 8 + which, seed, 32) * (float) (2 * r.range + 1)) - r.range;
        return std::clamp (drum ? note : scale.snapped (note), 0, 127);
    };
    const auto notesFor = [&] (int i)
    {
        auto notes = Notes::only (noteFor (i, 0));
        if (to.mostNotes() > 1) // now and then a chord: a third and a fifth over it
            for (int k = 1; k < 3; ++k)
                if (luck (i, seed, 33) * 100.0f < (float) r.amount * 0.5f)
                    notes = Notes::with (notes, std::clamp (scale.moved (Notes::at (notes, 0), 2 * k), 0, 127), to.mostNotes());
        return notes;
    };
    for (int i = 0; i < length; ++i)
    {
        auto& step = steps[(size_t) (first + i)];
        const auto& before = old[(size_t) (first + i)];
        switch (r.density)
        {
            case RandomSettings::flip: step = old[(size_t) (first + length - 1 - i)]; break;
            case RandomSettings::order:
            {
                // The notes that are there change places; the rests stay where they are.
                step = before;
                if (! before.isOn())
                    break;
                std::array<int, maxSteps> on {};
                int count = 0, mine = 0;
                for (int k = 0; k < length; ++k)
                    if (old[(size_t) (first + k)].isOn())
                    {
                        if (k == i) mine = count;
                        on[(size_t) count++] = first + k;
                    }
                for (int k = count - 1; k > 0; --k)
                    std::swap (on[(size_t) k], on[(size_t) std::min (k, (int) (luck (k, seed, 34) * (float) (k + 1)))]);
                step = old[(size_t) on[(size_t) mine]];
                break;
            }
            case RandomSettings::pitch:
                step = before;
                if (before.isOn())
                    step.notes = notesFor (i);
                break;
            case RandomSettings::human:
                step = before;
                step.changeSound ([&] (Sound& s)
                {
                    if (s.gate <= gate::longest)
                        s.gate = std::clamp (s.gate + (int) std::lround ((luck (i, seed, 35) - 0.5f) * 0.4f * (float) r.amount), 10, 95);
                    s.velocity = std::clamp (s.velocity + (int) std::lround ((luck (i, seed, 36) - 0.5f) * 0.5f * (float) r.amount), 1, 127);
                    s.offset = std::clamp ((int) std::lround ((luck (i, seed, 37) - 0.5f) * 0.3f * (float) r.amount), -45, 45);
                });
                break;
            default:
                step = Step();
                if (luck (i, seed, 38) * 100.0f < (float) r.density)
                    set (step, notesFor (i), 75 + (int) std::lround ((luck (i, seed, 39) - 0.5f) * 0.6f * (float) r.amount), 50);
        }
    }
}
} // namespace generate
} // namespace omega::oxione
