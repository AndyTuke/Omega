#pragma once

#include "Sequencer/Rd78Rhythms.h"

#include <Sequencer/DrumPlayer.h>

#include <algorithm>
#include <array>
#include <cstdint>

namespace omega::rd78
{
// A bar that plays something else, now and then or when asked for. What it plays may have steps of any size: they are
// timed from the place within the step now playing, so the pattern goes on counting underneath whatever its clock is.
// Audio thread.
class VariationBar
{
public:
    struct Settings
    {
        int kind = variationOff;
        bool automatic = false;
        int everyBars = 4;
    };

    void reset() noexcept { bar = -1; on = wanted = false; }
    void want() noexcept { wanted = true; }            // MANUAL: the next bar
    bool isOn() const noexcept { return on; }

    // The pattern has reached a step. True when that step is not to sound, as a variation has its bar.
    // other: what RHYTHM changes to.
    bool step (const Settings& s, const DrumSequencer& drums, const DrumPattern& other) noexcept
    {
        const int length = drums.lengthOf (drums.playingPattern()), perQuarter = drums.stepsPerQuarter(), at = drums.playingStep();
        const int perBar = std::min (length, 4 * perQuarter), bars = (length + perBar - 1) / perBar;
        const std::int64_t now = std::max<std::int64_t> (0, drums.timesRound()) * bars + at / perBar;
        if (now != bar)
        {
            bar = now;
            on = s.kind != variationOff && (wanted || (s.automatic && now % s.everyBars == s.everyBars - 1));
            wanted = false;
            last = -1;
            if (on)
            {
                const bool whole = s.kind == otherRhythm; // follows the pattern's own bars; the rest are one bar each
                playing = s.kind == silentBar ? DrumPattern() : whole ? other : fills[(std::size_t) (s.kind - firstFill)];
                from = whole ? (at / perBar) * perBar : 0;
            }
        }
        place = from + at % perBar;
        stepsPerQuarter = perQuarter;
        return on;
    }

    // Once a sample, after step(). True when the variation plays something now: hits() says what.
    bool next (float placeInStep) noexcept
    {
        if (! on || placeInStep < 0.0f)
            return false;
        const double quarters = ((double) place + std::min ((double) placeInStep, 0.9999)) / stepsPerQuarter;
        const int now = (int) (quarters * playing.stepsPerQuarter + 1.0e-4);
        if (now == last)
            return false;
        last = now;
        const int step = now % playing.length;
        due = {};
        due.step = step;
        for (int v = 0; v < numVoices; ++v)
            due.voices |= (std::uint32_t) (playing.hits[(std::size_t) v] >> step & 1u) << v;
        due.accent = (playing.accents >> step & 1u) != 0;
        return due.voices != 0;
    }
    const DrumSequencer::Hits& hits() const noexcept { return due; }

private:
    DrumPattern playing;
    DrumSequencer::Hits due;
    std::int64_t bar = -1;
    int from = 0, place = 0, stepsPerQuarter = 4, last = -1;
    bool on = false, wanted = false;
};
} // namespace omega::rd78
