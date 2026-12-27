#pragma once

#include <Audio/StateVariableFilter.h>

namespace omega
{
// A coil and a capacitor that sounds are passed through: loudest at one frequency, narrower with q.
struct Coil : StateVariableFilter
{
    void tune (double engineRate, double hz, float q) noexcept
    {
        prepare (engineRate);
        setResonance ((1.41f - 1.0f / q) / 1.39f);
        setCutoff (hz);
    }
    float next (float in) noexcept { return process (in).band; }
};
} // namespace omega
