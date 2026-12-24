#pragma once

#include <cmath>

namespace omega
{
// Rounds the corners off an envelope, as two small capacitors in a row on a synth's control line do.
// An envelope that turns in an instant clicks when a new note starts over a sounding one, even though
// its level never jumps; two stages take that click down by over 20 dB and cost about half a
// millisecond. Use it on envelopes and stepped control voltages, never on a jack, which may carry audio.
class CornerRounder
{
public:
    void prepare (double sampleRate) noexcept
    {
        coefficient = (float) (1.0 - std::exp (-1.0 / (stageSeconds * sampleRate)));
        reset();
    }

    void reset (float value = 0.0f) noexcept { first = second = value; }

    // Off passes the input straight through, for comparing by ear.
    void setOn (bool shouldRound) noexcept { on = shouldRound; }

    float process (float in) noexcept
    {
        first += coefficient * (in - first);
        second += coefficient * (first - second);
        if (in == 0.0f && std::fabs (second) < 1.0e-6f)
            reset(); // reach silence, not an endless tail
        return get (in);
    }

    // The value now, for the input last given.
    float get (float in) const noexcept { return on ? second : in; }

private:
    static constexpr double stageSeconds = 0.0002;
    float coefficient = 0.05f, first = 0.0f, second = 0.0f;
    bool on = true;
};
} // namespace omega
