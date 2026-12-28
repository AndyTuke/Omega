#pragma once

#include "Audio/Rd9Recordings.h"

#include <Audio/DrumCircuit.h>
#include <Audio/SixBit.h>
#include <Audio/SteppedSample.h>

#include <cmath>
#include <span>

namespace omega::rd9
{
// How a cymbal's amplifier dies away while its counter goes round once: decibels at so many bytes, as measured on recordings of the
// original. It is slow at first and ends soon after the last of the metal.
struct FadePoint { float bytes, decibels; };
inline constexpr FadePoint closedHatFade[] = { { 0, 0 }, { 180, 0 }, { 300, -0.5f }, { 600, -1.5f }, { 1200, -4 }, { 1800, -6 }, { 2400, -8.5f }, { 3000, -14.5f }, { 3600, -20 }, { 4200, -33 }, { 4800, -44 }, { 6000, -52 }, { 8192, -70 } };
inline constexpr FadePoint openHatFade[] = { { 0, 0 }, { 600, 0 }, { 1500, -2 }, { 3000, -8 }, { 4500, -10.5f }, { 6000, -14 }, { 7500, -18 }, { 9000, -22 }, { 12000, -30 }, { 13500, -35 }, { 15000, -39 }, { 18000, -58 }, { 24576, -80 } };
inline constexpr FadePoint crashFade[] = { { 0, -9 }, { 700, -3 }, { 1800, 0 }, { 5200, -1 }, { 9800, -4.5f }, { 14500, -8.5f }, { 19000, -11 }, { 23500, -15 }, { 28000, -21 }, { 30500, -28 }, { 32768, -45 } };
inline constexpr FadePoint rideFade[] = { { 0, 0 }, { 400, -4 }, { 3000, -6.5f }, { 7600, -12.5f }, { 14500, -17.5f }, { 19000, -20 }, { 23500, -23.5f }, { 28000, -28 }, { 30500, -32 }, { 32768, -43 } };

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
        since = bytes = 0.0;
    }
    void strike (std::span<const std::uint8_t> chip, std::span<const FadePoint> fade, float volts) noexcept
    {
        stop();
        player.start (chip);
        points = fade;
        reached = 0;
        gain = volts;
        since = bytes = 0.0;
    }
    void stop() noexcept
    {
        if (last != 0.0f)
            tail.cut (last);
        player.reset();
        last = 0.0f;
    }

    // clock: the counter's speed, which the fade keeps up with. faster: decibels a second more, which a DECAY knob asks for.
    float next (double clock, float faster) noexcept
    {
        if (! player.isSounding())
            return smooth.low (tail.next());
        bytes += clock / sampleRate;
        since += 1.0 / sampleRate;
        while (reached + 2 < points.size() && bytes >= points[reached + 1].bytes)
            ++reached;
        const auto& a = points[reached];
        const auto& b = points[reached + 1];
        const float decibels = a.decibels + (b.decibels - a.decibels) * ((float) bytes - a.bytes) / (b.bytes - a.bytes) - faster * (float) since;
        last = player.next (clock) * gain * std::exp (0.1151293f * decibels);
        return smooth.low (last + tail.next());
    }

private:
    SteppedSampleOf<sixbit::decode> player;
    CutTail tail;
    circuit::OnePole smooth;
    std::span<const FadePoint> points;
    std::size_t reached = 0;
    double sampleRate = 96000.0, since = 0.0, bytes = 0.0;
    float gain = 0.0f, last = 0.0f;
};
} // namespace omega::rd9
