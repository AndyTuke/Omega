#pragma once

#include <Audio/AntiderivativeShaper.h>
#include <Audio/DcBlocker.h>

#include <cmath>

namespace omega::volcanubass
{
// One triode with a resistor in its plate: a small dual valve such as the machine's. Its plate current follows Koren's formula
// ("Improved vacuum tube models for SPICE simulations", 1996) for a low-voltage tube, solved against the resistor once and
// kept as a table. It bends early and softly one way, late and hard the other: the even harmonics of a valve.
class TubeStage
{
public:
    TubeStage()
    {
        const double middle = plate (0.0);
        const double slope = (plate (0.02) - plate (-0.02)) / 0.04;
        shaper.build ([&] (double in) { return (plate (in) - middle) / slope; }, 12.0);
    }
    void prepare (double sampleRate) noexcept
    {
        shaper.reset();
        coupling.prepare (sampleRate);
    }
    // Volts at the grid either side of where it rests; a small one comes out as it went in.
    float process (float in) noexcept { return coupling.process (shaper.process (in)); }

private:
    static double plate (double in)
    {
        constexpr double supply = 30.0, load = 330.0e3, mu = 14.5, ex = 1.35, kg = 4400.0, kp = 70.0, kvb = 300.0, rest = -0.35;
        double grid = in + rest;
        if (grid > 0.0)
            grid = 0.45 * std::tanh (grid / 0.45); // it draws current from what drives it
        double low = 0.0, high = supply;
        for (int i = 0; i < 50; ++i) // the plate's voltage, where the tube and the resistor pass the same current
        {
            const double v = 0.5 * (low + high);
            const double e = v / kp * std::log1p (std::exp (kp * (1.0 / mu + grid / std::sqrt (kvb + v * v))));
            const double tube = std::pow (std::max (e, 0.0), ex) / kg * 0.5;
            (tube > (supply - v) / load ? high : low) = v;
        }
        return -0.5 * (low + high); // the plate turns the sound over; so do we, back again
    }
    AntiderivativeShaper<2048> shaper;
    DcBlocker coupling;
};
} // namespace omega::volcanubass
