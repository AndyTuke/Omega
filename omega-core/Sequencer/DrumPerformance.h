#pragma once

#include <Sequencer/DrumPlayer.h>

#include <algorithm>
#include <cstdint>

// What a drum machine's TRIGGER and AUTOFILL keys do on top of its pattern. Audio thread.
namespace omega
{
// While TRIGGER is held: the chosen drum so many times a step. It keeps to the parts of the step while the sequencer runs,
// and to the tempo while it does not. With neither repeat set, one hit when the key goes down.
class HeldRepeats
{
public:
    void reset() noexcept { was = false; atStep = atPart = -1; wait = 0; }

    // Once per sample, after DrumPlayer::next(). `play` is a hit by hand, which recording keeps; `hit` only sounds.
    template <typename Play, typename Hit>
    void tick (bool held, int parts, int stepRepeat, const DrumPlayer& player, double samplesPerStep, Play&& play, Hit&& hit) noexcept
    {
        const bool pressed = held && ! was;
        was = held;
        if (! held)
            return;
        if (parts == 0)
        {
            if (pressed && stepRepeat == 0)
                play();
            return;
        }
        if (! player.isRunning())
        {
            if (pressed || --wait <= 0)
            {
                play();
                wait = (int) (samplesPerStep / parts);
            }
            return;
        }
        const float place = player.placeInStep();
        const int step = player.playingStep(), part = place < 0.0f ? -1 : std::min (parts - 1, (int) (place * (float) parts));
        if (part >= 0 && ! pressed && (step != atStep || part != atPart))
        {
            if (part == 0) play(); // so that recording keeps it
            else           hit();
        }
        if (part >= 0)
        {
            atStep = step;
            atPart = part;
        }
    }

private:
    bool was = false;
    int atStep = -1, atPart = -1, wait = 0;
};

// AUTOFILL: from the next step to the end of the bar the machine's own fill plays in place of the pattern, then a crash.
class DrumFill
{
public:
    void want() noexcept { wanted = true; }
    void stop() noexcept { wanted = landing = false; left = 0; }
    bool isActive() const noexcept { return wanted || left > 0; }

    // One step of the pattern on its way to the drums. `ending`: the voices that play at full on the step after the fill.
    // fill (hits, at, length) gives a step of the fill.
    template <typename Fill>
    DrumSequencer::Hits process (DrumSequencer::Hits hits, int step, const DrumSequencer& patterns, std::uint32_t ending, Fill&& fill) noexcept
    {
        if (landing)
        {
            hits.voices |= ending;
            hits.soft &= ~ending;
            landing = false;
        }
        if (wanted)
        {
            const int bar = 4 * patterns.stepsPerQuarter(), end = std::min (patterns.lengthOf (patterns.playingPattern()), (step / bar + 1) * bar);
            if (end - step >= std::min (2, bar)) // too late for this bar: wait for the next
            {
                wanted = false;
                left = length = end - step;
            }
        }
        if (left > 0)
        {
            hits = fill (hits, length - left, length);
            landing = --left == 0;
        }
        return hits;
    }

private:
    bool wanted = false, landing = false;
    int left = 0, length = 0;
};
} // namespace omega
