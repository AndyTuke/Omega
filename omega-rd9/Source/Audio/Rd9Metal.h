#pragma once

#include "Audio/Rd9Recordings.h"

#include <Audio/DrumCircuit.h>
#include <Audio/SixBit.h>
#include <Audio/SteppedSample.h>

#include <cmath>

namespace omega::rd9
{
// One of the recorded cymbals: a counter steps through its chip, and an amplifier lets it die away. A new hit, or the other
// hat, takes its place without a click.
class Recorded
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        player.prepare (sampleRate);
        tail.prepare (sampleRate);
        smooth.prepare (sampleRate, 14000.0);
        gain = 0.0f;
        last = 0.0f;
        since = 0.0;
    }
    void strike (std::span<const std::uint8_t> chip, float volts) noexcept
    {
        stop();
        player.start (chip);
        gain = volts;
        since = 0.0;
    }
    void stop() noexcept
    {
        if (last != 0.0f)
            tail.cut (last);
        player.reset();
        last = 0.0f;
    }

    // The hats' decay, as measured on the original: slow at first, then ever faster.
    float nextHat (double clock, float seconds) noexcept
    {
        if (! player.isSounding())
            return smooth.low (tail.next());
        since += 1.0 / sampleRate;
        const float u = (float) since / (0.48f * seconds);
        return next (clock, std::exp (-1.5f * u * std::sqrt (std::sqrt (u))));
    }
    // The cymbals': worked out from how far the counter has got, so a slower one also lasts longer.
    float nextCymbal (double clock) noexcept
    {
        if (! player.isSounding())
            return smooth.low (tail.next());
        since += clock / sampleRate / 32768.0;
        return next (clock, std::exp (-3.3f * (float) since));
    }

private:
    float next (double clock, float envelope) noexcept
    {
        last = player.next (clock) * gain * envelope;
        return smooth.low (last + tail.next());
    }

    SteppedSampleOf<sixbit::decode> player;
    CutTail tail;
    circuit::OnePole smooth;
    double sampleRate = 96000.0, since = 0.0;
    float gain = 0.0f, last = 0.0f;
};
} // namespace omega::rd9
