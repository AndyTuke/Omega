#pragma once

namespace omega
{
// What a converter puts out: a value held until the next. Each step's edge is placed between samples (a two-point polyBLEP),
// so that only the engine's own sample grid is hidden and not the steps; it costs one sample of delay. Once a sample: begin(),
// stepTo() for each new value, end().
class StepHold
{
public:
    void reset() noexcept { held = waiting = before = now = 0.0f; }
    void begin() noexcept
    {
        before = waiting;
        now = 0.0f;
    }
    // since: how long ago the edge was, in samples. settling: how far the hold gets towards the value, 1 all the way.
    void stepTo (float value, float since, float settling = 1.0f) noexcept
    {
        const float step = settling * (value - held);
        before += 0.5f * since * since * step;
        now -= 0.5f * (1.0f - since) * (1.0f - since) * step;
        held += step;
    }
    float end() noexcept
    {
        waiting = held + now;
        return before;
    }
    // The sound is over, and nothing is to come.
    float finish() noexcept
    {
        waiting = 0.0f;
        return before;
    }
    float value() const noexcept { return held; }

private:
    float held = 0.0f, waiting = 0.0f, before = 0.0f, now = 0.0f;
};
} // namespace omega
