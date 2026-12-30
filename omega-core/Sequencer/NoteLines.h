#pragma once

#include <Sequencer/HeldKeys.h>
#include <Sequencer/MotionSequencer.h>
#include <Sequencer/StepNotePlayer.h>

namespace omega
{
// What plays the notes of a machine with a MotionSequencer and a StepNotes: the sequence's lines, the keys, and the keys written
// down while recording. On a line of one note at a time a key held down plays instead of the sequence; with more, along with it.
// The instrument is any object with
//     void begin (int line, const StepNotePlayer::Event&, bool byHand);
//     void end (int line, int note);
// Audio thread only.
template <int numLines>
class NoteLines
{
public:
    NoteLines (MotionSequencer& s, StepNotes& n) noexcept : sequence (s), notes (n) { sequence.attachNotes (notes); }

    void reset() noexcept
    {
        for (auto& p : players)
            p.reset();
        for (auto& h : held)
            h.clear();
    }

    // The sequence has come to a step. plays (line): whether that line is in use at all.
    template <typename Plays>
    void step (bool recording, Plays&& plays) noexcept
    {
        const auto& hits = sequence.hits();
        const int pattern = sequence.patterns().playingPattern();
        for (int line = 0; line < numLines; ++line)
        {
            auto& p = players[(std::size_t) line];
            bool sounds = hits.has (line) && plays (line) && ! sequence.isErasing();
            if (recording && oneAtATime() && p.anyDown() && ! p.isWriting (hits.step))
            {
                sequence.patterns().setHit (pattern, line, hits.step, false); // the key held down goes on over it
                sounds = false;
            }
            p.step (notes, pattern, line, hits.step, sounds, sequence.stepSamples());
        }
    }

    // One sample, after the sequence's.
    template <typename Instrument>
    void next (Instrument& instrument) noexcept
    {
        for (int line = 0; line < numLines; ++line)
        {
            const auto play = [&] (const StepNotePlayer::Event& e)
            {
                if (oneAtATime() && held[(std::size_t) line].size() > 0)
                    return;
                if (e.begins)
                    instrument.begin (line, e, false);
                else if (! held[(std::size_t) line].has (e.note))
                    instrument.end (line, e.note);
            };
            auto& p = players[(std::size_t) line];
            if (sequence.hasStopped())
                p.stop (play);
            p.next (play);
        }
    }

    template <typename Instrument>
    void press (Instrument& instrument, int line, int note, int velocity) noexcept
    {
        held[(std::size_t) line].press (note);
        instrument.begin (line, { note, velocity, true, false, false }, true);
        if (const int step = sequence.record (line); step >= 0)
            players[(std::size_t) line].press (notes, sequence.patterns().playingPattern(), line, step, note, velocity, (int) (sequence.lateness() * (float) StepNote::latePartsOfStep));
    }

    template <typename Instrument>
    void release (Instrument& instrument, int note) noexcept
    {
        for (int line = 0; line < numLines; ++line)
            if (auto& keys = held[(std::size_t) line]; keys.has (note))
            {
                const bool wasLast = keys.last() == note;
                keys.release (note);
                players[(std::size_t) line].release (notes, line, note, sequence.stepSamples());
                if (! oneAtATime() || keys.size() == 0)
                    instrument.end (line, note);
                else if (wasLast)
                    instrument.begin (line, { keys.last(), 100, true, true, false }, true); // back to the one still down, without a new start
            }
    }

private:
    bool oneAtATime() const noexcept { return notes.notesPerStep() == 1; }

    MotionSequencer& sequence;
    StepNotes& notes;
    std::array<StepNotePlayer, numLines> players;
    std::array<HeldKeys, numLines> held;
};
} // namespace omega
