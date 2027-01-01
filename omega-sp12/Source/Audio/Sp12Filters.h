#pragma once

#include "Audio/Sp12Circuit.h"

#include <array>
#include <cmath>
#include <cstddef>

namespace omega::sp12
{
// A small network of resistors and capacitors, solved as it stands: g v + c dv/dt = (input, 0, ...), v the voltages at its
// nodes, the last of them the output. Trapezoidal, and right at one frequency of choice.
template <std::size_t size>
class Network
{
public:
    using Matrix = std::array<std::array<double, size>, size>;
    void prepare (double sampleRate, const Matrix& g, const Matrix& c, double inputConductance, double rightAtHz) noexcept
    {
        const double w = 6.283185307179586 * rightAtHz, perStep = 0.5 * w / std::tan (0.5 * w / sampleRate);
        Matrix left {}, right {};
        for (std::size_t i = 0; i < size; ++i)
            for (std::size_t j = 0; j < size; ++j)
            {
                left[i][j] = perStep * c[i][j] + 0.5 * g[i][j];
                right[i][j] = perStep * c[i][j] - 0.5 * g[i][j];
            }
        const auto inverse = inverted (left);
        for (std::size_t i = 0; i < size; ++i)
        {
            drive[i] = 0.5 * inputConductance * inverse[i][0];
            for (std::size_t j = 0; j < size; ++j)
            {
                keep[i][j] = 0.0;
                for (std::size_t k = 0; k < size; ++k)
                    keep[i][j] += inverse[i][k] * right[k][j];
            }
        }
        reset();
    }
    void reset() noexcept { nodes.fill (0.0); lastInput = 0.0; }
    double process (double in) noexcept
    {
        std::array<double, size> next {};
        for (std::size_t i = 0; i < size; ++i)
        {
            next[i] = drive[i] * (in + lastInput);
            for (std::size_t j = 0; j < size; ++j)
                next[i] += keep[i][j] * nodes[j];
        }
        nodes = next;
        lastInput = in;
        return nodes.back();
    }

private:
    static Matrix inverted (Matrix m) noexcept // by elimination; these networks need no swapping of rows
    {
        Matrix out {};
        for (std::size_t i = 0; i < size; ++i)
            out[i][i] = 1.0;
        for (std::size_t i = 0; i < size; ++i)
        {
            const double scale = 1.0 / m[i][i];
            for (std::size_t j = 0; j < size; ++j)
            {
                m[i][j] *= scale;
                out[i][j] *= scale;
            }
            for (std::size_t k = 0; k < size; ++k)
                if (const double share = m[k][i]; k != i)
                    for (std::size_t j = 0; j < size; ++j)
                    {
                        m[k][j] -= share * m[i][j];
                        out[k][j] -= share * out[i][j];
                    }
        }
        return out;
    }
    Matrix keep {};
    std::array<double, size> drive {}, nodes {};
    double lastInput = 0.0;
};

// The filter of channels 3 to 6: a plain pole that leans on the op-amp stage behind it, and a second stage.
class FixedFilter
{
public:
    void prepare (double sampleRate, const circuit::FixedFilterParts& p) noexcept
    {
        using namespace circuit;
        const auto siemens = [] (double kilohms) { return 1.0e-3 / kilohms; };
        const double a = siemens (p.in), b = siemens (p.second), c = siemens (p.third), d = siemens (p.fourth), e = siemens (p.fifth);
        const double corner = 1.0e3 / (6.283185307179586 * p.fourth * 1.0e6 * std::sqrt (feedbackFarads * groundFarads));
        first.prepare (sampleRate, {{ { a + b, -b, 0.0 }, { -b, b + c, -c }, { 0.0, -c, c } }},
                       {{ { firstFarads, 0.0, 0.0 }, { 0.0, feedbackFarads, -feedbackFarads }, { 0.0, 0.0, groundFarads } }}, a, corner);
        second.prepare (sampleRate, {{ { d + e, -e }, { -e, e } }}, {{ { feedbackFarads, -feedbackFarads }, { 0.0, groundFarads } }}, d, corner);
    }
    void reset() noexcept { first.reset(); second.reset(); }
    float process (float in) noexcept { return (float) second.process (first.process (in)); }

private:
    Network<3> first;
    Network<2> second;
};

// The filter of channels 1 and 2, which a blow opens and which closes on the sound behind it.
class DynamicFilter
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        refill = 1.0 - std::exp (-every / (circuit::refillSeconds * sampleRate));
        empty = 1.0 - std::exp (-every / (circuit::emptyingSeconds * sampleRate));
        volts = circuit::restingVolts;
        reset();
    }
    void reset() noexcept { stages.fill (0.0); count = 0; }
    void strike() noexcept { emptying = (int) (0.003 * sampleRate / every); count = 0; }
    float process (float in) noexcept
    {
        if (count == 0)
        {
            volts += emptying > 0 ? empty * (circuit::emptiedVolts - volts) : refill * (circuit::restingVolts - volts);
            emptying -= emptying > 0 ? 1 : 0;
            const double hz = circuit::dynamicHz (volts);
            slow = share (hz);
            quick = share (hz * circuit::quickStage);
            count = every;
        }
        --count;
        double v = in;
        for (std::size_t i = 0; i < stages.size(); ++i)
        {
            const double step = (i < 3 ? slow : quick) * (v - stages[i]);
            v = step + stages[i];
            stages[i] = v + step;
        }
        return (float) v;
    }
    double hertz() const noexcept { return circuit::dynamicHz (volts); }

private:
    static constexpr int every = 8; // samples between two looks at the capacitor
    double share (double hz) const noexcept
    {
        const double g = std::tan (3.141592653589793 * std::min (hz / sampleRate, 0.45));
        return g / (1.0 + g);
    }
    std::array<double, 4> stages {};
    double sampleRate = 96000.0, volts = circuit::restingVolts, refill = 0.001, empty = 0.1, slow = 0.5, quick = 0.5;
    int emptying = 0, count = 0;
};
} // namespace omega::sp12
