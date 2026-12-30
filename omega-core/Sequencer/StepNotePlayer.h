#pragma once

#include <Sequencer/StepNotes.h>

#include <array>
#include <cmath>

namespace omega
{
// Plays one line of a StepNotes in time, and writes down what is played by hand. The step it is on is the MotionSequencer's;
// which voice plays a note is the engine's. Audio thread only.
class StepNotePlayer
{
public:
    // A note begins or ends. slides: it takes over from the one before without a new start. A line of one note at a time
    // lets the next one begin before it ends the last, so an instrument hears whether they touch.
    struct Event { int note, velocity; bool begins, slides, accent; };

    void reset() noexcept
    {
        sounding = {};
        keys = {};
        lastStep = -1;
    }

    // The line has come to a step. sounds: the sequence has it on.
    void step (const StepNotes& notes, int pattern, int line, int which, bool sounds, int stepSamples) noexcept
    {
        const bool oneAtATime = notes.notesPerStep() == 1;
        bool tied = false;
        for (auto& s : sounding)
            if (s.isOn && s.slides)
            {
                s.slides = false;
                s.left = sounds && oneAtATime && notes.hasNotes (pattern, line, which) ? stepSamples : 1; // the new one ends it, or nothing goes on
                tied = s.left > 1;
            }
        if (! sounds)
            return;
        for (int i = 0; i < notes.notesPerStep(); ++i)
        {
            const auto n = notes.note (pattern, line, which, i);
            if (! n.isThere())
                continue;
            Sounding* free = &sounding[0];
            for (auto& s : sounding)
                if (! s.isOn && s.wait == 0)
                {
                    free = &s;
                    break;
                }
            free->isOn = false;
            free->what = n;
            free->wait = 1 + n.lateness * stepSamples / StepNote::latePartsOfStep;
            free->left = std::max (1, (int) ((std::int64_t) n.length * stepSamples / StepNote::partsOfStep));
            free->follows = tied;
            free->slides = false;
            if (n.slide)
                free->left = 4 * stepSamples; // until the next step, or not for ever when the clock stops
            free->mayTie = n.slide;
            free->alone = oneAtATime;
        }
    }

    // One sample. Calls what (Event) for each note that begins or ends on it.
    template <typename What>
    void next (What&& what) noexcept
    {
        for (auto& s : sounding)
            if (s.isOn && --s.left <= 0)
                end (s, what);
        for (auto& s : sounding)
            if (s.wait > 0 && --s.wait == 0)
            {
                what (Event { s.what.note, s.what.velocity, true, s.follows, s.what.accent });
                for (auto& other : sounding)
                    if (&other != &s && other.isOn && (s.alone || other.what.note == s.what.note))
                    {
                        if (other.what.note == s.what.note)
                            other.isOn = false; // struck again: its end is not the new one's
                        else
                            end (other, what);
                    }
                s.isOn = true;
                s.slides = s.mayTie;
            }
        for (auto& k : keys)
            k.held += k.isDown ? 1 : 0;
    }

    // Ends everything: the sequence has stopped.
    template <typename What>
    void stop (What&& what) noexcept
    {
        for (auto& s : sounding)
        {
            if (s.isOn)
                end (s, what);
            s.wait = 0;
        }
        lastStep = -1;
        keys = {};
    }

    // ---- Playing by hand, while recording. The step is where the sequencer puts it; its hit is set there.
    // A step's first new note takes the place of what was on it; others played with it are added.
    void press (StepNotes& notes, int pattern, int line, int step, int note, int velocity, int lateness = 0) noexcept
    {
        const bool withOthers = step == lastStep && anyDown();
        if (! withOthers)
            notes.clear (pattern, line, step);
        StepNote n;
        n.note = note;
        n.velocity = std::max (1, velocity);
        n.length = StepNote::partsOfStep;
        n.lateness = lateness;
        notes.add (pattern, line, step, n);
        lastStep = step;
        for (auto& k : keys)
            if (! k.isDown)
            {
                k = { true, note, step, pattern, 0 };
                break;
            }
    }
    // Its length is how long the key was down.
    void release (StepNotes& notes, int line, int note, int stepSamples) noexcept
    {
        for (auto& k : keys)
            if (k.isDown && k.note == note)
            {
                k.isDown = false;
                for (int i = 0; i < notes.notesPerStep(); ++i)
                    if (auto n = notes.note (k.pattern, line, k.step, i); n.isThere() && n.note == note)
                    {
                        n.length = std::clamp ((int) std::lround ((double) k.held * StepNote::partsOfStep / std::max (1, stepSamples)), 1, StepNote::longest);
                        notes.setNote (k.pattern, line, k.step, n, i);
                    }
            }
    }
    bool anyDown() const noexcept
    {
        for (const auto& k : keys)
            if (k.isDown)
                return true;
        return false;
    }
    bool isWriting (int step) const noexcept { return anyDown() && step == lastStep; }

private:
    struct Sounding
    {
        StepNote what;
        int wait = 0, left = 0; // samples until it begins, and until it ends
        bool isOn = false, slides = false, mayTie = false, follows = false, alone = false;
    };
    struct Key { bool isDown = false; int note = 0, step = 0, pattern = 0, held = 0; };

    template <typename What>
    static void end (Sounding& s, What&& what) noexcept
    {
        s.isOn = s.slides = false;
        what (Event { s.what.note, 0, false, false, false });
    }

    std::array<Sounding, 16> sounding {};
    std::array<Key, 16> keys {};
    int lastStep = -1;
};
} // namespace omega
