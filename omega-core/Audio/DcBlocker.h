#pragma once

#include <cmath>

namespace omega
{
// Removes a constant offset (a narrow pulse wave, a biased fold) by taking away a very slow average,
// as the coupling capacitors in an analogue synth do. Put it just before an amplifier: a voltage that
// sits off centre there becomes a thump each time a note opens or closes. Jacks stay unblocked, so
// slow control voltages still pass through the patch bay.
class DcBlocker
{
public:
    void prepare (double sampleRate) noexcept
    {
        coefficient = 1.0 - std::exp (-6.283185307179586 * cornerHz / sampleRate);
        average = 0.0;
    }

    float process (float in) noexcept
    {
        average += coefficient * ((double) in - average);
        return (float) ((double) in - average);
    }

private:
    static constexpr double cornerHz = 3.0; // well below the lowest note, so bass keeps its shape
    double coefficient = 0.0002, average = 0.0;
};
} // namespace omega
