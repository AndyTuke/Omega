#pragma once

#include <Audio/Coil.h>
#include <Audio/StruckCapacitor.h>

namespace omega
{
// Hands that do not quite meet: three short bursts, then the room.
class Clap
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        hands.prepare (sampleRate, 0.0006);
        hands.setTimeConstant (0.0045);
        room.prepare (sampleRate, 0.001);
        room.setTimeConstant (0.045);
        coil.tune (sampleRate, 1150.0, 1.6f);
        left = 0;
    }
    void hit (float newStrength) noexcept
    {
        strength = newStrength;
        left = 3;
        wait = 0;
    }
    float next (float noise) noexcept
    {
        if (left > 0 && --wait <= 0)
        {
            hands.hit (strength);
            if (--left == 0)
                room.hit (0.6f * strength);
            wait = (int) (0.0105 * sampleRate);
        }
        return coil.next (noise * (hands.next() + room.next()));
    }

private:
    StruckCapacitor hands, room;
    Coil coil;
    double sampleRate = 96000.0;
    float strength = 0.0f;
    int left = 0, wait = 0;
};
} // namespace omega
