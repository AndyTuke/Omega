#pragma once

#include <Sequencer/DrumPlayer.h>
#include <Sequencer/DrumSteps.h>

#include <algorithm>
#include <array>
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

// What a pattern asks of its hits besides playing: only by chance, as a flam, or several times within the step.
class StepExtras
{
public:
    void reset() noexcept { waiting.fill ({}); }

    // A new step. chance: 0 to 1, for the hits left to it. hit (voice, isGrace) plays one now; isGrace: the light one before a flam.
    template <typename Hit>
    void play (const DrumSequencer::Hits& hits, float chance, int flamSamples, int stepSamples, std::uint32_t& dice, Hit&& hit) noexcept
    {
        for (int v = 0; v < DrumPattern::maxVoices; ++v)
        {
            if (! hits.has (v))
                continue;
            if ((hits.maybe >> v & 1u) != 0 && (float) (nextRandom (dice) & 0xffffu) >= chance * 65536.0f)
                continue;
            const int times = hits.times (v);
            const bool flam = times == 1 && (hits.flam >> v & 1u) != 0 && flamSamples > 0;
            hit (v, flam);
            waiting[(std::size_t) v] = flam ? Waiting { 1, flamSamples, flamSamples } : Waiting { times - 1, stepSamples / times, stepSamples / times };
        }
    }
    // Once per sample.
    template <typename Hit>
    void tick (Hit&& hit) noexcept
    {
        for (std::size_t v = 0; v < waiting.size(); ++v)
            if (auto& w = waiting[v]; w.left > 0 && --w.wait <= 0)
            {
                --w.left;
                w.wait = w.every;
                hit ((int) v);
            }
    }

private:
    struct Waiting { int left = 0, wait = 0, every = 0; };
    std::array<Waiting, DrumPattern::maxVoices> waiting {};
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
