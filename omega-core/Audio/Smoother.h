#pragma once

#include <cmath>

namespace omega
{
// Glides a value towards its target with a one-pole filter, so knob moves don't click.
class Smoother
{
public:
    void prepare (double sampleRate, double timeSeconds = 0.005) noexcept
    {
        coefficient = (float) (1.0 - std::exp (-1.0 / (timeSeconds * sampleRate)));
    }

    void setTarget (float newTarget) noexcept { target = newTarget; }
    void snapTo (float value) noexcept { target = current = value; }

    float next() noexcept
    {
        current += coefficient * (target - current);
        return current;
    }

    float getCurrent() const noexcept { return current; }
    float getTarget() const noexcept { return target; }

private:
    float current = 0.0f, target = 0.0f, coefficient = 0.01f;
};
} // namespace omega
